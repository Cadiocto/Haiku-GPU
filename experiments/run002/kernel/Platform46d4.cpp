// SPDX-License-Identifier: MIT
// Kernel-only, single boot, single driver. The trusted UEFI platform must
// honor DMAR opt-in/RMRR and refrain from reprogramming OS-owned hardware.
// There is no attempt here to lock SMM or to make a PCI ID prove custody.
#include <KernelExport.h>
#include <kernel.h>
#include <boot_item.h>
#include <lock.h>
#include <stdlib.h>
#include <util/AutoLock.h>
#include <vm/vm_page.h>
#include "BootReservationCheck.h"
#include "CandidatePlatformContract.h"
#include "NativeEnginePark.h"
#include "N150DmarProfile.h"
#include "Run002DmarSnapshot.h"
#include "VtdReservedRange.h"
#include "FirstFailure.h"

using namespace n150_copy;
namespace {
mutex sLock;
n150_platform_status sStatus{};
n150_platform_status_v2 sStatusV2{};
n150_display_owner_info* sDisplay=nullptr;
uint64_t sEpoch=0;
Qualified46d4 sProfile{};
DmarLayout sLayout{};
NativeScanoutInfo sScan{};
NativeEnginePark sEngines;
bool sTried=false,sGranted=false,sParked=false,sPoison=false;
area_id sPicture=-1;
void* sPixels=nullptr;
const n150_efi::Inventory* sInventory=nullptr;

bool liveBoot()
{
	size_t size=0;
	const void* item=get_boot_item(N150_CANDIDATE_BOOT_ITEM,&size);
	return item && size==1 && *static_cast<const uint8_t*>(item)==1;
}
bool snapshot(DmarLayout& d)
{
	n150_dmar_snapshot_module_info* api=nullptr;
	if (get_module(RENKU_N150_DMAR_MODULE,reinterpret_cast<module_info**>(&api))!=B_OK)
		return false;
	auto* bytes=static_cast<uint8_t*>(malloc(RENKU_N150_DMAR_CAPACITY));
	size_t len=0;
	const bool ok=bytes && api->snapshot(bytes,RENKU_N150_DMAR_CAPACITY,&len)==B_OK && len==136
		&& (bytes[37]&4) && decodeN150DmarV2(bytes,len,0,d);
	free(bytes);
	put_module(RENKU_N150_DMAR_MODULE);
	return ok;
}
bool raw(uint64_t e)
{
	return e && e==sEpoch && !sPoison && !gKernelShutdown && sDisplay
		&& sDisplay->check_display(e);
}
bool check(uint64_t e)
{
	MutexLocker guard(sLock);
	const bool ok=raw(e) && (!sParked || sEngines.held(false));
	if (e && e==sEpoch && !ok) sPoison=true;
	return ok;
}
status_t describe(Qualified46d4* p)
{
	MutexLocker guard(sLock);
	if (!p || sTried || sEpoch || gKernelShutdown) return B_NOT_ALLOWED;
	sTried=true;
	sStatus.phase=N150_LIVE;
	if (!liveBoot()) return B_NOT_ALLOWED;
	sStatus.phase=N150_DMAR;
	if (!snapshot(sLayout)) return B_BAD_DATA;
	sStatus.phase=N150_PANEL;
	n150_display_owner_info* display=nullptr;
	if (get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&display))!=B_OK)
		return B_ENTRY_NOT_FOUND;
	// This short discovery lease has no write privileges. The actual
	// grant below repeats the scan under the final display/config epoch.
	uint64_t lease=0;
	const status_t r=display->hold_display(&lease);
	const bool sampled=r==B_OK && display->scanout(lease,&sScan)==B_OK;
	if (r==B_OK && display->release_display(lease,true)!=B_OK) {
		sPoison=true; sDisplay=display;
		return B_BUSY;
	}
	put_module(RENKU_N150_DISPLAY_OWNER);
	if (!sampled) return B_BAD_DATA;
	sStatus.phase=N150_PROFILE;
	// Preserve the firmware surface. Reserve a bounded candidate window
	// in mappable GGTT, then require exactly zero PTEs for all seven slots.
	uint64_t top=sScan.bar2.bytes;
	if (top>UINT64_C(1)<<30) top=UINT64_C(1)<<30;
	constexpr uint64_t window=2u<<20;
	if (top<3*window) return B_NOT_SUPPORTED;
	GgttSpan allowed{top-window,window};
	if (overlaps(allowed,sScan.active)) {
		if (sScan.active.offset<2*window) return B_NOT_SUPPORTED;
		allowed.offset=(sScan.active.offset-window)&~(window-1);
	}
	// The v4 display owner has verified exact 00:02.0/46D4/rev0 and
	// subsystem against ECAM. Select its Gen12LP register/command formats.
	// These selectors do not assert forcewake, idle or completed jobs.
	sProfile={uint16_t(sScan.pciIdentity>>16),uint16_t(sScan.pciSubsystem),
		uint16_t(sScan.pciSubsystem>>16),sLayout.units[0].segment,sScan.revision,engineLayout(sScan),
		sScan.bar0,sScan.bar2,sScan.ecam,allowed,
		{sLayout.units[0].mmio,sLayout.units[1].mmio}};
	if (!actual46d4(sProfile,sLayout,sScan)) return B_BAD_DATA;
	*p=sProfile;
	return B_OK;
}
status_t retain(uint64_t e,const Qualified46d4* p)
{
	MutexLocker guard(sLock);
	if (!p || !sTried || sEpoch || sPoison || !e || gKernelShutdown || !liveBoot()
		|| !actual46d4(*p,sLayout,sScan) || p->ggttAllowed.offset!=sProfile.ggttAllowed.offset
		|| p->ggttAllowed.bytes!=sProfile.ggttAllowed.bytes) return B_NOT_ALLOWED;
	sStatus.phase=N150_RETAIN;
	if (get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&sDisplay))!=B_OK)
		return B_ENTRY_NOT_FOUND;
	NativeScanoutInfo live{};
	if (!sDisplay->check_display(e) || sDisplay->scanout(e,&live)!=B_OK
		|| !sameNativeScanout(live,sScan)) {
		put_module(RENKU_N150_DISPLAY_OWNER); sDisplay=nullptr;
		return B_BAD_DATA;
	}
	sEpoch=e;
	return B_OK;
}
bool grant(void*,uint64_t e,const DmarLayout& d,const NativeScanoutInfo& scan,
	DmaRange& aperture,unsigned& bits,uint16_t& domain)
{
	MutexLocker guard(sLock);
	const auto reject=[&](uint32_t reason,int32_t status) {
		n150_latch_first_failure(sStatusV2,N150_FAIL_STAGE_ACQUIRE_GRANT,reason,status);
		return false;
	};
	if (!raw(e) || sGranted)
		return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	sStatus.phase=N150_DOMAIN;
	DmarLayout verify{};
	if (!snapshot(verify))
		return reject(N150_FAIL_DMAR_SNAPSHOT_FAILED,B_BAD_DATA);
	if (!actual46d4(sProfile,d,scan) || !actual46d4(sProfile,verify,scan))
		return reject(N150_FAIL_PROFILE_MISMATCH,B_BAD_DATA);
	if (!sameNativeScanout(scan,sScan))
		return reject(N150_FAIL_SCANOUT_MISMATCH,B_BAD_DATA);
	if (d.addressBits!=39 || d.unitCount!=2 || d.rangeCount!=1
		|| !d.units[0].endpointN150 || d.units[0].includeAll
		|| d.units[1].endpointN150 || !d.units[1].includeAll
		|| d.units[0].ambiguousScope || d.units[1].ambiguousScope)
		return reject(N150_FAIL_SCOPE_MISMATCH,B_NOT_ALLOWED);
	if (!sameRange(d.reserved[0],sLayout.reserved[0])
		|| !sameRange(d.reserved[0],verify.reserved[0]))
		return reject(N150_FAIL_RMRR_MISMATCH,B_BAD_DATA);
	sStatus.phase=N150_EFI;
	size_t bytes=0;
	const auto* item=get_boot_item(N150_EFI_INVENTORY_ITEM,&bytes);
	if (!item)
		return reject(N150_FAIL_EFI_MISSING,B_ENTRY_NOT_FOUND);
	if (bytes!=sizeof(n150_efi::Inventory)
		|| reinterpret_cast<uintptr_t>(item)%alignof(n150_efi::Inventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	sInventory=static_cast<const n150_efi::Inventory*>(item);
	if (!n150_efi::valid(*sInventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	// Fresh, single-requester namespace. Never allocate in the firmware
	// identity ranges. The dedicated unit is globally flushed before TES.
	constexpr uint64_t size=2u<<20;
	const DmaRange isolated[]{scan.bar0,scan.bar2,scan.stolen,scan.ecam,d.reserved[0],
		{d.units[0].mmio,4096},{d.units[1].mmio,4096}};
	for (unsigned i=1;i<=128;++i) {
		const DmaRange candidate{kVaLimit-i*size,size};
		bool clear=true;
		for (auto r:isolated) if (vtdOverlap(candidate,r)) clear=false;
		if (!clear) continue;
		aperture=candidate; bits=d.addressBits; domain=2;
		sGranted=true;
		if (!raw(e)) {
			sGranted=false;
			return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		}
		return true;
	}
	return reject(N150_FAIL_APERTURE_UNAVAILABLE,B_NO_MEMORY);
}
bool reserved(void*,uint64_t e,DmaRange range,uint32_t failureStage)
{
	MutexLocker guard(sLock);
	const auto reject=[&](uint32_t reason,int32_t status) {
		n150_latch_first_failure(sStatusV2,failureStage,reason,status);
		return false;
	};
	if (!raw(e) || !sGranted)
		return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!sInventory || !n150_efi::valid(*sInventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	if (!vtdRange(range,kVaLimit))
		return reject(N150_FAIL_TABLE_ADDRESS_INVALID,B_BAD_VALUE);
	if (n150_efi::classify(*sInventory,range.start,range.bytes)==n150_efi::kUnknown)
		return reject(N150_FAIL_TABLE_NOT_IN_INVENTORY,B_NOT_ALLOWED);
	for (uint64_t at=range.start;at<range.start+range.bytes;at+=B_PAGE_SIZE) {
		const auto* page=vm_lookup_page(at/B_PAGE_SIZE);
		if (page && page->State()!=PAGE_STATE_UNUSED)
			return reject(N150_FAIL_TABLE_VM_OWNED,B_NOT_ALLOWED);
	}
	if (!vtdRangeExcluded(range,kVaLimit,[](uint64_t at) {
			const auto* page=vm_lookup_page(at/B_PAGE_SIZE);
			return !page || page->State()==PAGE_STATE_UNUSED;
		}))
		return reject(N150_FAIL_TABLE_NOT_RESERVED,B_NOT_ALLOWED);
	return true;
}
bool park(void*,uint64_t e)
{
	MutexLocker guard(sLock);
	if (!raw(e) || !sGranted || sParked || sPicture>=0 || sEngines.attempted()) return false;
	sStatus.phase=N150_PICTURE;
	sPicture=create_area("n150 private scanout comparison",&sPixels,B_ANY_KERNEL_ADDRESS,
		4800*1920,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (sPicture<0 || !sPixels || sDisplay->picture(e,sPixels,false)!=B_OK) return false;
	sParked=sEngines.begin(sScan,e,raw,sStatus);
	return sParked;
}
bool parked(void*,uint64_t e)
{
	MutexLocker guard(sLock);
	return raw(e) && sGranted && sParked && sEngines.held(true);
}
bool unpark(void*,uint64_t e)
{
	MutexLocker guard(sLock);
	if (!raw(e) || !sGranted) return false;
	if (sParked) sStatus.phase=N150_UNPARK;
	if (!sEngines.finish()) { sPoison=true; return false; }
	sParked=false;
	if (sPicture>=0) {
		if (sStatus.parked)
			sStatus.picture=sDisplay->picture(e,sPixels,true)==B_OK ? 1 : 2;
		if (delete_area(sPicture)!=B_OK) { sPoison=true; return false; }
		sPicture=-1; sPixels=nullptr;
	}
	if (sStatus.restored && sStatus.picture==1) sStatus.phase=N150_COMPLETE;
	return raw(e);
}
void record(void*,uint64_t e,n150_phase phase,uint64_t cap,uint64_t ecap,
	uint32_t oldAw,uint32_t selected)
{
	MutexLocker guard(sLock);
	if (!e || e!=sEpoch || !sGranted) return;
	sStatus.phase=phase;
	sStatus.cap=cap; sStatus.ecap=ecap;
	if (selected) sStatus.selectedAw=selected;
	if (phase==N150_ARMED) { sStatus.priorAw=oldAw; sStatus.formatKnown=1; }
	if (phase==N150_RESTORED) sStatus.restored=1;
}
void failure(void*,uint64_t e,uint32_t stage,uint32_t code,int32_t nativeStatus)
{
	MutexLocker guard(sLock);
	if ((sEpoch && e!=sEpoch) || !sTried) return;
	n150_latch_first_failure(sStatusV2,stage,code,nativeStatus);
}
void dmaState(void*,uint64_t e,uint32_t state)
{
	MutexLocker guard(sLock);
	if ((sEpoch && e!=sEpoch) || !sTried || state>N150_DMA_QUARANTINED) return;
	sStatusV2.dmaTransition=state;
}
void cleanup(void*,uint64_t e,int32_t status,uint32_t state)
{
	MutexLocker guard(sLock);
	if ((sEpoch && e!=sEpoch) || !sTried || state>N150_DMA_QUARANTINED) return;
	sStatusV2.cleanupStatus=status;
	sStatusV2.dmaTransition=state;
}
status_t release(uint64_t e)
{
	MutexLocker guard(sLock);
	if (!raw(e) || sParked || sPicture>=0 || sEngines.attempted()) return B_BUSY;
	sEpoch=0; sInventory=nullptr; sGranted=false;
	put_module(RENKU_N150_DISPLAY_OWNER); sDisplay=nullptr;
	return B_OK;
}
status_t translation(NativeTranslatedHandoff* out)
{
	if (!out) return B_BAD_VALUE;
	*out={nullptr,grant,parked,reserved,park,unpark,record,failure,dmaState,cleanup};
	return B_OK;
}
status_t diagnostics(n150_platform_status* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	*out=sStatus;
	out->version=1;
	out->liveBoot=liveBoot();
	return B_OK;
}
status_t diagnosticsV2(n150_platform_status_v2* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	*out=sStatusV2;
	out->v1=sStatus;
	out->v1.version=1;
	out->v1.liveBoot=liveBoot();
	out->version=2;
	out->size=sizeof(*out);
	return B_OK;
}
status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 platform owner");
		sStatusV2.version=2;
		sStatusV2.size=sizeof(sStatusV2);
		sStatusV2.cleanupStatus=N150_NATIVE_STATUS_UNSET;
		sStatusV2.outcome=N150_REPORT_NOT_RUN;
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	if (sEpoch || sPoison || sDisplay) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
n150_platform_contract_info sContract={{RENKU_N150_PLATFORM_CONTRACT,B_KEEP_LOADED,ops},
	describe,retain,check,release,translation,diagnostics,diagnosticsV2};
}
extern "C" {
module_info* modules[]={&sContract.info,nullptr};
}
