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
#include "GgttGate.h"
#include "N150DmarProfile.h"
#include "Run002DmarSnapshot.h"
#include "VtdReservedRange.h"
#include "VtdPredecessor.h"
#include "FirstFailure.h"
#include "CachePolicyReportState.h"
#ifdef N150_DESKTOP_LIVE_PORTS
#include "NativeBoardAuthorities.h"
#ifdef __HAIKU__
#include "CandidateBootExercise.h"
#endif
#endif

using namespace n150_copy;
namespace {
#ifdef N150_DESKTOP_LIVE_PORTS
// Keep these in the independent platform image, never in the consumer.
NativeIrisIssuer sIrisIssuer;
n150_media::NativeMediaIssuer sMediaIssuer;
using Bank=NativeBoardAuthorities<sIrisIssuer,sMediaIssuer>;
Bank sBank;
auto sRegistration=Bank::registration<sBank>();
auto sIrisTable=Bank::iris();
auto sMediaTable=Bank::media();
#endif
mutex sLock;
n150_platform_status sStatus{};
n150_platform_status_v2 sStatusV2{};
bool sCleanupReported=false;
status_t sViewRelease=B_OK;
CachePolicyReportState sCachePolicyReport;
n150_display_owner_info* sDisplay=nullptr;
uint64_t sEpoch=0;
Qualified46d4 sProfile{};
DmarLayout sLayout{};
NativeScanoutInfo sScan{};
NativeEnginePark sEngines;
#ifdef N150_DESKTOP_SESSION
NativeEnginePark sPause;
unsigned sPeer=0;
#endif
bool sTried=false,sGranted=false,sParked=false,sPoison=false;
uint32_t sParkStage=N150_FAIL_STAGE_DMA_TRANSITION;
// The first successful park snapshot remains immutable until firmware
// custody is released. Subsequent parks have a separate local snapshot.
struct Frame {
	area_id id=-1;
	void* pixels=nullptr;
	bool valid=false;
};
Frame sReference,sLocal;
Frame* sCycle=nullptr;
const n150_efi::Inventory* sInventory=nullptr;
uint64_t sPriorClaimed[VtdPredecessor::maximum]{};
size_t sPriorClaimedCount=0;

bool hasPriorClaim(uint64_t page)
{
	for (size_t i = 0; i < sPriorClaimedCount; ++i) {
		if (sPriorClaimed[i] == page)
			return true;
	}
	return false;
}

bool liveBoot()
{
	size_t size=0;
	const void* item=get_boot_item(N150_CANDIDATE_BOOT_ITEM,&size);
	return item && size==1 && *static_cast<const uint8_t*>(item)==1;
}
// Failure-only diagnostics. The first ledger is immutable; release snapshots
// and final cleanup observations are not permission or restoration witnesses.
void tracePlatform(const char* step,uint64_t epoch,status_t rc,
	const char* gateOp="none",int32_t gateCode=-1)
{
#if defined(__HAIKU__) && defined(N150_DESKTOP_LIVE_PORTS)
	if (!sStatusV2.firstFailure && rc==B_OK) return;
	n150_session_tag prefix;
	const char* sid=n150_session_prefix(prefix) ? prefix+sizeof("n150_sid=")-1:"unavailable";
	dprintf("N150_BCS_FAILED origin=platform step=%s sid=%.32s gen=%llu stage=%u first=%u native=%ld rc=%ld dma=%u cleanup=%ld cleanup_reported=%u gate_op=%s gate_result=%ld\n",
		step,sid,(unsigned long long)epoch,unsigned(sStatusV2.failureStage),unsigned(sStatusV2.firstFailure),
		long(sStatusV2.nativeStatus),long(rc),unsigned(sStatusV2.dmaTransition),long(sStatusV2.cleanupStatus),
		unsigned(sCleanupReported),gateOp,long(gateCode));
#else
	(void)step; (void)epoch; (void)rc; (void)gateOp; (void)gateCode;
#endif
}
void latchPlatform(uint32_t stage,uint32_t code,int32_t nativeStatus,
	const char* gateOp="none",int32_t gateCode=-1)
{
	if (n150_latch_first_failure(sStatusV2,stage,code,nativeStatus))
		tracePlatform("first",sEpoch,nativeStatus,gateOp,gateCode);
}
void cleanupRefusal(status_t status);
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
	const status_t put=put_module(RENKU_N150_DMAR_MODULE);
	if (put!=B_OK) {
		sPoison=true;
		cleanupRefusal(put);
		return false;
	}
	return ok;
}
// Serialize the single owner's transitions. The kernel gate independently
// bars new writers and clones across all park/unpark cycles.
bool sGated=false,sConfirmed=false;
uint32_t sCause=0,sWork=0,sRecovery=0;
bool gateResult(int32_t r,bool initial=false,const char* op="check")
{
	if (r==N150_GATE_OK) return true;
	if (!sCause) {
		sCause=!initial ? 3 : r==N150_GATE_WRITER ? 1 : r==N150_GATE_ALIAS ? 2
			: r==N150_GATE_UNAVAILABLE ? 6 : 3;
	}
	latchPlatform(initial ? N150_FAIL_STAGE_ACQUIRE_PROFILE
		: N150_FAIL_STAGE_DMA_TRANSITION,initial ? N150_FAIL_SCANOUT_REVALIDATION
		: N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED,op,r);
	return false;
}
#ifdef __HAIKU__
struct TimeScope {
	unsigned long long& total;
	bigtime_t start=system_time();
	~TimeScope() { total+=system_time()-start; }
};
unsigned long long rawCount,rawTime,parkTime,unparkTime;
#endif
bool raw(uint64_t e)
{
#ifdef __HAIKU__
	++rawCount;
	TimeScope timer{rawTime};
#endif
	if (!e || e!=sEpoch || sPoison || !sDisplay) return false;
	// Before ARMED a failing table read owns the precise fault code.
	// Keep the original display/return observations until format is known.
	if (!gKernelShutdown && sGated && sConfirmed && sStatus.formatKnown) {
		const auto result=sDisplay->screen(e,N150_SCREEN_AUDIT,false);
		if (result!=N150_SCREEN_RECOVERY_ONLY) return gateResult(result);
		gateResult(N150_GATE_LOST);
		return true; // recovery only, firstFailure now blocks admission
	}
	if (gKernelShutdown || !sDisplay->check_display(e)) {
		if (sGated && sConfirmed && sStatus.formatKnown) gateResult(N150_GATE_LOST);
		return false;
	}
	if (!sGated) return true;
	if (!gateResult(sDisplay->screen(e,N150_SCREEN_CHECK,true))) return false;
	if (sConfirmed) gateResult(sDisplay->screen(e,N150_SCREEN_CHECK,false));
	return true;
}
bool confirm(void*,uint64_t e,const NativeScanoutInfo& scan)
{
	MutexLocker guard(sLock);
	// The dedicated unit is armed with TES off. All runs are reserved
	// and covered by the identity-preserving part of the future root.
	if (!sGated || sConfirmed || !sGranted || !raw(e) || !sameNativeScanout(scan,sScan))
		return gateResult(N150_GATE_LOST,true,"confirm_precheck");
	sConfirmed=gateResult(sDisplay->screen(e,N150_SCREEN_CONFIRM,false),true,"confirm");
	return sConfirmed;
}
bool admissible(uint64_t e)
{
	return raw(e) && sGranted && sGated && sConfirmed && !sStatusV2.firstFailure
		&& sDisplay->exclusive(e);
}
bool enter(void*,uint64_t e,bool recovery)
{
	MutexLocker guard(sLock);
	if (!sGated || !sConfirmed || !sGranted
		|| !(recovery ? raw(e) : (!sRecovery && admissible(e)))) return false;
	if (!gateResult(sDisplay->screen(e,N150_SCREEN_ENTER,recovery))) return false;
	++(recovery ? sRecovery : sWork);
	return true;
}
bool leave(void*,uint64_t e,bool recovery)
{
	MutexLocker guard(sLock);
	auto& depth=recovery ? sRecovery : sWork;
	if (!depth || !sGated || !sDisplay || !e || e!=sEpoch) return false;
	--depth;
	return gateResult(sDisplay->screen(e,N150_SCREEN_LEAVE,recovery)) && raw(e)
		&& (recovery || !sStatusV2.firstFailure);
}
bool check(uint64_t e)
{
	MutexLocker guard(sLock);
	bool ok=raw(e);
#ifdef N150_DESKTOP_SESSION
	if (ok && sPeer && (!sWork || sParked || !sPause.peersHeld(sPeer))) {
		latchPlatform(N150_FAIL_STAGE_DMA_TRANSITION,
			N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		ok=false;
	}
#endif
	if (ok && sParked && !sEngines.held(true)) {
		// Record the actual failure before a downstream power/route
		// check sees poison and can only report a generic loss.
		latchPlatform(sParkStage,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		ok=false;
	}
	if (e && e==sEpoch && !ok) sPoison=true;
	return ok;
}
status_t refuse(uint32_t stage,uint32_t code,status_t status)
{
	latchPlatform(stage,code,status);
	return status;
}
// Under sLock. Keep the first cleanup failure, including a real B_NO_MEMORY.
void recordCleanup(int32_t status)
{
	if (sCleanupReported && sStatusV2.cleanupStatus!=B_OK) return;
	sStatusV2.cleanupStatus=status;
	sCleanupReported=true;
}
void cleanupRefusal(status_t status)
{
	latchPlatform(N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,status);
	recordCleanup(status);
}
status_t describe(Qualified46d4* p)
{
	MutexLocker guard(sLock);
	if (!p)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_PROFILE_MISMATCH,B_BAD_VALUE);
	if (sTried || sEpoch)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_BUSY);
	if (gKernelShutdown)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	sTried=true;
	sCachePolicyReport.reset();
	sStatus.phase=N150_LIVE;
	if (!liveBoot())
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_WRONG_SCOPE,B_NOT_ALLOWED);
	sStatus.phase=N150_DMAR;
	if (!snapshot(sLayout))
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_DMAR_SNAPSHOT_FAILED,B_BAD_DATA);
	sStatus.phase=N150_PANEL;
	n150_display_owner_info* display=nullptr;
	const status_t opened=get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&display));
	if (opened!=B_OK)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_IDENTITY_LEASE_REJECTED,opened);
	// This short discovery lease has no write privileges. The actual grant
	// repeats the scan under the final display/config epoch.
	uint64_t lease=0;
	const status_t held=display->hold_display(&lease);
	const status_t sampledStatus=held==B_OK ? display->scanout(lease,&sScan) : held;
	const bool sampled=held==B_OK && sampledStatus==B_OK;
	if (held==B_OK && sampledStatus!=B_OK)
		refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_SCANOUT_MISMATCH,sampledStatus);
	if (held==B_OK) {
		const status_t released=display->release_display(lease,true);
		if (released!=B_OK) {
			sPoison=true; sDisplay=display;
			cleanupRefusal(released);
			return B_BUSY;
		}
	}
	if (!sampled)
		refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,
			held!=B_OK ? N150_FAIL_IDENTITY_LEASE_REJECTED : N150_FAIL_SCANOUT_MISMATCH,
			held!=B_OK ? held : sampledStatus);
	const status_t put=put_module(RENKU_N150_DISPLAY_OWNER);
	if (put!=B_OK) {
		sPoison=true; sDisplay=display;
		cleanupRefusal(put);
		return B_BUSY;
	}
	if (!sampled) return held!=B_OK ? held : sampledStatus;
	sStatus.phase=N150_PROFILE;
	// This value constrains the profile. Permit actual PTE pages only
	// after SCREEN_CONFIRM, inside the retained work epoch.
	GgttSpan allowed{};
	if (!candidateCeiling(sScan,allowed))
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_APERTURE_UNAVAILABLE,B_NOT_SUPPORTED);
	// The v6 display owner has verified exact 00:02.0/46D4/rev0 and
	// subsystem against ECAM. Select its Gen12LP register/command formats.
	// These selectors do not assert forcewake, idle or completed jobs.
	sProfile={uint16_t(sScan.pciIdentity>>16),uint16_t(sScan.pciSubsystem),
		uint16_t(sScan.pciSubsystem>>16),sLayout.units[0].segment,sScan.revision,engineLayout(sScan),
		sScan.bar0,sScan.bar2,sScan.ecam,allowed,
		{sLayout.units[0].mmio,sLayout.units[1].mmio}};
	if (!actual46d4(sProfile,sLayout,sScan))
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_PROFILE_MISMATCH,B_BAD_DATA);
	*p=sProfile;
	return B_OK;
}
status_t retain(uint64_t e,const Qualified46d4* p)
{
	MutexLocker guard(sLock);
	if (!p)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_PROFILE_MISMATCH,B_BAD_VALUE);
	if (!sTried || sEpoch || sPoison || !e)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (gKernelShutdown)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!liveBoot())
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_WRONG_SCOPE,B_NOT_ALLOWED);
	if (!actual46d4(*p,sLayout,sScan) || p->ggttAllowed.offset!=sProfile.ggttAllowed.offset
		|| p->ggttAllowed.bytes!=sProfile.ggttAllowed.bytes)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_PROFILE_MISMATCH,B_BAD_DATA);
	sStatus.phase=N150_RETAIN;
	const status_t opened=get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&sDisplay));
	if (opened!=B_OK)
		return refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_IDENTITY_LEASE_REJECTED,opened);
	const auto abandon=[&](uint32_t cause,status_t status) {
		const auto first=refuse(N150_FAIL_STAGE_ACQUIRE_PROFILE,cause,status);
		const auto put=put_module(RENKU_N150_DISPLAY_OWNER);
		if (put==B_OK) sDisplay=nullptr;
		else { sPoison=true; cleanupRefusal(put); }
		return first;
	};
	if (!sDisplay->check_display(e))
		return abandon(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	NativeScanoutInfo live{};
	const status_t scanout=sDisplay->scanout(e,&live);
	if (scanout!=B_OK || !sameNativeScanout(live,sScan)) {
		return abandon(N150_FAIL_SCANOUT_MISMATCH,scanout!=B_OK ? scanout : B_BAD_DATA);
	}
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!sIrisIssuer.retainBoard(e,sProfile,sLayout,sScan))
		return abandon(N150_FAIL_PROFILE_MISMATCH,B_BAD_DATA);
#endif
	sEpoch=e;
	return B_OK;
}
bool grant(void*,uint64_t e,const DmarLayout& d,const NativeScanoutInfo& scan,
	DmaRange& aperture,unsigned& bits,uint16_t& domain)
{
	MutexLocker guard(sLock);
	const auto reject=[&](uint32_t reason,int32_t status) {
		latchPlatform(N150_FAIL_STAGE_ACQUIRE_GRANT,reason,status);
		return false;
	};
	if (!raw(e) || sGranted || sGated)
		return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!sDisplay->screen || !sDisplay->exclusive)
		return gateResult(N150_GATE_UNAVAILABLE,true,"take_precheck");
	if (!gateResult(sDisplay->screen(e,N150_SCREEN_TAKE,false),true,"take")) return false;
	sGated=true;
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
		latchPlatform(failureStage,reason,status);
		return false;
	};
	if (!raw(e) || !sGranted)
		return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!sInventory || !n150_efi::valid(*sInventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	if (!vtdRange(range,kVaLimit))
		return reject(N150_FAIL_TABLE_ADDRESS_INVALID,B_BAD_VALUE);

	const bool priorReservation = failureStage == N150_FAIL_STAGE_PRIOR_RESERVATION;
	const bool priorRead = failureStage == N150_FAIL_STAGE_PRIOR_TABLE_READ;
	const bool priorRecheck = failureStage == N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
	if (priorReservation || priorRead || priorRecheck) {
		if (range.bytes != B_PAGE_SIZE || (range.start & (B_PAGE_SIZE - 1))
			|| !n150_efi::isPredecessorCandidate(*sInventory, range.start, range.bytes))
			return reject(N150_FAIL_TABLE_NOT_IN_INVENTORY,B_NOT_ALLOWED);

		const uint64_t page = range.start / B_PAGE_SIZE;
		if (hasPriorClaim(page))
			return true;
		// Tree revalidation may only reread pages claimed by the first immutable
		// snapshot. It must never extend the claim set.
		if (priorRecheck || sPriorClaimedCount >= VtdPredecessor::maximum)
			return reject(N150_FAIL_TABLE_NOT_RESERVED,B_NOT_ALLOWED);

		const status_t claimed = vm_page_claim_range_inuse(page, 1);
		if (claimed != B_OK) {
			const uint32_t reason = claimed == B_BUSY
				? N150_FAIL_TABLE_VM_OWNED : N150_FAIL_TABLE_NOT_RESERVED;
			return reject(reason,claimed);
		}
		// The VM claim is permanent for this boot. Record it only after the
		// allocator has atomically removed this exact PFN from FREE/CLEAR.
		sPriorClaimed[sPriorClaimedCount++] = page;
		return true;
	}

	// RMRR and scanout backing are never broadened to loader/boot-services
	// memory. Those EFI classes only describe predecessor-table provenance.
	if (!n150_efi::isReservedOrNvs(*sInventory, range.start, range.bytes))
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
// Called under sLock. A mismatch vetoes work, but never impersonates
// loss of the engine lease: verified retirement and rollback still run.
void pictureFailure(uint64_t e,uint32_t stage,status_t status,bool compare)
{
	(void)raw(e); // Distinguish loss during the copy from a read failure.
	if (!sCause) sCause=compare && status==B_BAD_DATA ? 5 : 4;
	sStatus.picture=2;
	refuse(stage,N150_FAIL_SCANOUT_REVALIDATION,status);
}
void compareFrame(uint64_t e,const Frame& frame)
{
	if (!frame.valid) return;
#ifdef N150_DESKTOP_SESSION
	// An approved WC clone may have drawn into the same scanout since
	// capture. Verify its live PCI, mapping and exact backing inventory.
	// Record a distinct result; never promote it to boot picture equality.
	if (sDisplay->mutablePanel && sDisplay->mutablePanel(e)) {
		if (sStatus.picture!=2) sStatus.picture=3;
		return;
	}
#endif
	const status_t r=sDisplay->picture(e,frame.pixels,true);
	if (r!=B_OK) pictureFailure(e,N150_FAIL_STAGE_DMA_RESTORE,r,true);
	else if (sStatus.picture!=2) sStatus.picture=1;
}
bool removeFrame(Frame& frame)
{
	if (frame.id>=0) {
		const status_t removed=delete_area(frame.id);
		if (removed!=B_OK) {
			sPoison=true;
			cleanupRefusal(removed);
			return false;
		}
	}
	frame=Frame{};
	return true;
}
status_t workStatus(void*,uint64_t e)
{
	MutexLocker guard(sLock);
	if (e && e==sEpoch && sStatusV2.firstFailure) return sStatusV2.nativeStatus;
	if (!raw(e) || !sGranted || !sGated || !sConfirmed) return B_NOT_ALLOWED;
	return sStatusV2.firstFailure ? sStatusV2.nativeStatus : B_OK;
}
bool requestLegacy(void*,uint64_t e,const LegacyEntry& entry)
{
	MutexLocker guard(sLock);
	return sWork && !sRecovery && !sParked && !sCycle && admissible(e)
		&& sStatusV2.dmaTransition==N150_DMA_NOT_STARTED && sEngines.request(e,entry,admissible)
		&& gateResult(sDisplay->screen(e,N150_SCREEN_KEEP_PCI,false));
}
bool park(void*,uint64_t e,ParkPurpose purpose,const BcsReturn* retired)
{
	MutexLocker guard(sLock);
#ifdef __HAIKU__
	TimeScope timer{parkTime};
#endif
#ifdef N150_DESKTOP_SESSION
	if (sPeer || sPause.attempted()) return false;
#endif
	// Reuse the existing parked transaction. No new frame or STOP.
	if (purpose==ParkPurpose::SealReturn) {
		if (!retired && sRecovery && sParked && sGranted && sGated && raw(e)
			&& sStatusV2.dmaTransition==N150_DMA_ACTIVE && sEngines.sealReturn(e)) return true;
		latchPlatform(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		sPoison=true;
		return false;
	}
	const bool returning=purpose==ParkPurpose::Restore;
	const bool cleanup=purpose==ParkPurpose::CacheRestore;
	const uint32_t failureStage=returning ? N150_FAIL_STAGE_DMA_RESTORE
		: cleanup ? N150_FAIL_STAGE_CLEANUP : N150_FAIL_STAGE_DMA_TRANSITION;
	// Explicit purpose survives phase changes during scanout and STOP.
	if ((retired && (!returning || !retired->valid(e)))
		|| (returning && (!sRecovery || sStatusV2.dmaTransition!=N150_DMA_ACTIVE))
		|| (cleanup && !sRecovery)
		|| (!returning && !cleanup && (sRecovery || !sWork))) {
		refuse(failureStage,N150_FAIL_ENGINE_PARK_REJECTED,B_NOT_ALLOWED);
		return false;
	}
	if (!raw(e)) {
		refuse(failureStage,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return false;
	}
	if (!sGated || !sConfirmed || (!sRecovery && (!sWork || !admissible(e)))) return false;
	if (!sGranted || sParked || sCycle || sLocal.id>=0 || sEngines.attempted()
		|| (sReference.id>=0 && !sReference.valid)) {
		refuse(failureStage,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		return false;
	}
	sStatus.phase=N150_PICTURE;
	sCycle=sReference.valid ? &sLocal : &sReference;
	Frame& frame=*sCycle;
	frame.id=create_area("n150 private scanout comparison",&frame.pixels,B_ANY_KERNEL_ADDRESS,
		4800*1920,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	const status_t captured=frame.id<0 ? frame.id : !frame.pixels ? B_BAD_DATA
		: sDisplay->picture(e,frame.pixels,false);
	if (captured!=B_OK) {
		pictureFailure(e,failureStage,captured,false);
		return false;
	}
	frame.valid=true;
	if (sCycle==&sLocal) compareFrame(e,sReference);
	if (!sRecovery && !admissible(e)) return false;
	sParkStage=failureStage;
	sEngines.phase(cleanup ? BcsOriginal::Cache : returning ? BcsOriginal::Vtd : BcsOriginal::Capture);
	sParked=sEngines.begin(sScan,e,raw,sStatus,retired);
	if (!sParked || (purpose==ParkPurpose::Activate && !sEngines.saveOriginal(e))) {
		refuse(failureStage,N150_FAIL_ENGINE_PARK_REJECTED,B_NOT_ALLOWED);
		return false;
	}
	// First cache-policy park, with TES off, AML and the display
	// lease held. Reserve VA before releasing STOP. Later VT-d and
	// cleanup parks cannot mint another reservation.
	if (purpose==ParkPurpose::Cache && sCycle==&sReference && !sRecovery && sWork && admissible(e)
		&& sEngines.held(true)) {
		const auto* gate=ggttGate();
		if (gate && gate->takeover)
			(void)gate->takeover(e,sScan.bar0.start,sScan.ggc,
				{sScan.bar2.start,sScan.bar2.bytes},{sScan.stolen.start,sScan.stolen.bytes},
				{sScan.active.offset,sScan.active.bytes},sStatus.engines);
	}
	return true;
}
bool parked(void*,uint64_t e)
{
	MutexLocker guard(sLock);
	if (!sGranted || !sGated || !sParked || !(sRecovery ? raw(e) : admissible(e))) return false;
	if (sEngines.held(true)) return true;
	latchPlatform(sParkStage,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
	sPoison=true;
	return false;
}
bool unpark(void*,uint64_t e)
{
	MutexLocker guard(sLock);
#ifdef __HAIKU__
	TimeScope timer{unparkTime};
#endif
#ifdef N150_DESKTOP_SESSION
	if (sPeer || sPause.attempted()) return false;
#endif
	if (!sRecovery || !raw(e) || !sGranted) {
		sPoison=true; cleanupRefusal(B_BUSY); return false;
	}
	if (sParked) sStatus.phase=N150_UNPARK;
	if (!sEngines.finish()) {
		sPoison=true; cleanupRefusal(B_BUSY); return false;
	}
	// V1 parked records history. Only this cycle proves a valid pair.
	if (sParked && sCycle && sCycle->valid) {
		compareFrame(e,*sCycle);
		if (sCycle==&sLocal) compareFrame(e,sReference);
	}
	sParked=false;
	sCycle=nullptr;
	if (!removeFrame(sLocal)) return false;
	if (!sReference.valid && !removeFrame(sReference)) return false;
	if (!raw(e)) { sPoison=true; cleanupRefusal(B_NOT_ALLOWED); return false; }
	return true;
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
	if (!sCause && code==N150_FAIL_SCANOUT_REVALIDATION && stage==N150_FAIL_STAGE_ACQUIRE_PROFILE)
		sCause=3; // map or remapper changed at confirmation
	latchPlatform(stage,code,nativeStatus);
}
void latchLocked(uint32_t stage,uint32_t code,int32_t nativeStatus)
{
	// The boot exercise can fail before describe() is reached (for example,
	// when its profile module is absent). Latching itself marks this one-shot
	// attempt as tried; it does not grant or retain any hardware ownership.
	sTried=true;
	latchPlatform(stage,code,nativeStatus);
	if (stage==N150_FAIL_STAGE_CLEANUP && code==N150_FAIL_PLATFORM_RELEASE_FAILED
		&& nativeStatus!=B_OK) {
		// The boot owner still had a profile/module reference after DMA
		// release. Its failed put invalidates the combined completion.
		if (sStatus.phase==N150_COMPLETE) sStatus.phase=N150_UNPARK;
		recordCleanup(nativeStatus);
		sPoison=true;
	}
}
// reportOps runs under the loader lock. The ordinary owner path can call
// put_module with sLock held, so never take sLock in reportOps. The contract
// is B_KEEP_LOADED. Publish the first deferred error under the snapshot lock.
void checkViewReleaseLocked()
{
	// Never revoke a live owner's recovery through a concurrent reader.
	if (sEpoch || sDisplay) return;
	const auto status=__atomic_exchange_n(&sViewRelease,status_t(B_OK),__ATOMIC_ACQUIRE);
	if (status!=B_OK)
		latchLocked(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,status);
}
void latchFailure(uint32_t stage,uint32_t code,int32_t nativeStatus)
{
	MutexLocker guard(sLock);
	checkViewReleaseLocked();
	latchLocked(stage,code,nativeStatus);
}
void cachePolicy(void*,uint64_t e,const CachePolicyDiagnostic& evidence)
{
	MutexLocker guard(sLock);
	// The callback may update the report only under the exact retained IGD
	// epoch that owns the DMA translation and the dedicated BCS0 route.
	if (!sTried || !sEpoch || e!=sEpoch || !sGranted) return;
	sCachePolicyReport.record(sEpoch,sGranted,e,evidence,B_BAD_DATA);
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
	if (status!=B_OK)
		latchPlatform(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,status);
	recordCleanup(status);
	// A successful gate return alone cannot certify the later AML and
	// display releases. Publish COMPLETE only on the final owner callback.
	if (e && !sEpoch && !sDisplay && !sGated && !sPoison && !sStatusV2.firstFailure
		&& sStatus.restored && sStatus.picture==1 && sStatus.parked
		&& sStatusV2.cleanupStatus==B_OK && state==N150_DMA_RESTORED)
		sStatus.phase=N150_COMPLETE;
	sStatusV2.dmaTransition=(sStatusV2.cleanupStatus!=B_OK
		&& (state==N150_DMA_ACTIVE || state==N150_DMA_ATTEMPTED))
		? N150_DMA_QUARANTINED : state;
	tracePlatform("cleanup_final",e,status);
}
status_t release(uint64_t e)
{
	MutexLocker guard(sLock);
	if (!raw(e) || sWork || sRecovery || sParked || sCycle || sLocal.id>=0 || sEngines.attempted()) {
		tracePlatform("release_guard",e,B_BUSY);
		return B_BUSY;
	}
	if (sReference.valid) {
		compareFrame(e,sReference);
		if (!raw(e)) {
			sPoison=true; cleanupRefusal(B_NOT_ALLOWED);
			tracePlatform("release_revalidate",e,B_BUSY);
			return B_BUSY;
		}
	}
	if (!removeFrame(sReference)) {
		tracePlatform("release_frame",e,B_BUSY);
		return B_BUSY;
	}
	if (sGated) {
		const int32_t r=sDisplay->screen(e,N150_SCREEN_FINISH,true);
		if (!gateResult(r,false,"finish") && r!=N150_GATE_RETURNED_REVOKED) {
			sPoison=true; cleanupRefusal(B_BUSY);
			tracePlatform("release_gate",e,B_BUSY);
			return B_BUSY;
		}
		sGated=sConfirmed=false;
	}
	const status_t put=put_module(RENKU_N150_DISPLAY_OWNER);
	if (put!=B_OK) {
		sPoison=true;
		cleanupRefusal(put);
		tracePlatform("release_put",e,put);
		return B_BUSY;
	}
	tracePlatform("release_done",e,B_OK);
#ifdef __HAIKU__
	dprintf("tl17_platform raw=%llu raw_us=%llu park_us=%llu unpark_us=%llu\n",
		rawCount,rawTime,parkTime,unparkTime);
#endif
	sEpoch=0; sInventory=nullptr; sGranted=false;
	sDisplay=nullptr;
	return B_OK;
}
status_t translation(NativeTranslatedHandoff* out)
{
	if (!out) return B_BAD_VALUE;
	*out={&sEngines.clock(),grant,parked,reserved,park,unpark,record,failure,dmaState,cleanup,cachePolicy,workStatus,enter,leave,confirm,&sEngines.baseline(),requestLegacy};
	return B_OK;
}
status_t scanoutDetail(n150_scanout_detail* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	*out={1,sizeof(*out),sCause,0};
	return B_OK;
}
status_t diagnostics(n150_platform_status* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	checkViewReleaseLocked();
	*out=sStatus;
	out->version=1;
	out->liveBoot=liveBoot();
	return B_OK;
}
void snapshotLocked(n150_platform_status_v2* out)
{
	*out=sStatusV2;
	out->v1=sStatus;
	out->v1.version=1;
	out->v1.liveBoot=liveBoot();
	out->version=2;
	out->size=sizeof(*out);
}
status_t diagnosticsV2(n150_platform_status_v2* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	checkViewReleaseLocked();
	if (sCleanupReported && sStatusV2.cleanupStatus==N150_NATIVE_STATUS_UNSET)
		return B_BAD_DATA;
	snapshotLocked(out);
	return B_OK;
}
void snapshotLockedV3(n150_platform_status_v3* out)
{
	checkViewReleaseLocked();
	snapshotLocked(&out->snapshot);
	out->version=3;
	out->size=sizeof(*out);
	out->cleanupReported=sCleanupReported ? 1u : 0u;
	out->reserved=0;
}
status_t diagnosticsV3(n150_platform_status_v3* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	snapshotLockedV3(out);
	return B_OK;
}
status_t diagnosticsV4(n150_platform_status_v4* out)
{
	if (!out) return B_BAD_VALUE;
	MutexLocker guard(sLock);
	n150_platform_status_v3 v3{};
	snapshotLockedV3(&v3);
	sCachePolicyReport.snapshot(v3,*out);
	return n150_valid_platform_status_v4(*out) ? B_OK : B_BAD_DATA;
}
// Hold the original provider for the full lifetime of this read-only view.
// Only the original provider initializes or destroys the shared mutex.
status_t reportOps(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		module_info* owner=nullptr;
		return get_module(RENKU_N150_PLATFORM_CONTRACT,&owner);
	}
	if (op==B_MODULE_UNINIT) {
		const auto status=put_module(RENKU_N150_PLATFORM_CONTRACT);
		if (status!=B_OK) {
			status_t expected=B_OK;
			__atomic_compare_exchange_n(&sViewRelease,&expected,status,false,
				__ATOMIC_RELEASE,__ATOMIC_RELAXED);
		}
		return status;
	}
	return B_BAD_VALUE;
}
status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 platform owner");
		sStatusV2.version=2;
		sStatusV2.size=sizeof(sStatusV2);
		sCleanupReported=false;
		sCachePolicyReport.reset();
		sStatusV2.cleanupStatus=N150_NATIVE_STATUS_UNSET;
		sStatusV2.outcome=N150_REPORT_NOT_RUN;
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	// Fusion, GGTT and the panel are not a scheduling interface. On
	// cold adoption this resident owner keeps the retired engine closed
	// to all new leases, even on a manual module-unload request.
	if (sEpoch || sPoison || sDisplay || sEngines.baseline().adoption) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
#ifdef N150_DESKTOP_SESSION
bool canLend(uint64_t e)
{
	return sWork && !sRecovery && !sParked && !sCycle && !sEngines.attempted()
		&& sStatusV2.dmaTransition==N150_DMA_ACTIVE && admissible(e);
}
volatile uint32_t* pausePeer(uint64_t e,unsigned i,const BcsPause& receipt)
{
	MutexLocker guard(sLock);
	const auto& image=sEngines.baseline();
	if (sPeer || sPause.attempted() || (i!=1 && i!=2) || !canLend(e)
		|| !receipt.retired.valid(e) || image.epoch!=e || image.fault
		|| image.gt.failed() || image.ctl.failed() || receipt.retired.oldStop!=image.stop
		|| receipt.retired.graphics!=image.graphics || !receipt.retired.before.same(image.ring))
		return nullptr;
	sPeer=i;
	if (sPause.pause(sScan,e,raw,receipt) && canLend(e)) {
		auto* page=sPause.peer(i);
		if (page && !(uintptr_t(page)&4095)) return page;
	}
	refuse(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
	sPoison=true;
	return nullptr;
}
bool peerHeld(uint64_t e,unsigned i)
{
	MutexLocker guard(sLock);
	return i && i==sPeer && canLend(e) && sPause.peersHeld(i);
}
bool sampleRender(uint64_t e,RenderPower& out)
{
	MutexLocker guard(sLock);
	return sPeer==1 && canLend(e) && sPause.sampleRender(sScan.bar0,out);
}
bool resumePeer(uint64_t e,unsigned i,const n150_media::VcsParkReturn* proof,const RcsParkReturn* render)
{
	MutexLocker guard(sLock);
	if (!i || i!=sPeer || !canLend(e)) return false;
	if (proof && (i!=2 || !sPause.rememberVcs(e,*proof))) return false;
	if (render && (i!=1 || !sPause.rememberRcs(e,*render))) return false;
	if (sPause.resume() && canLend(e) && (!proof || sEngines.rememberVcs(e,*proof))
		&& (!render || sEngines.rememberRcs(e,*render))) {
		sPeer=0;
		return true;
	}
	refuse(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
	sPoison=true;
	return false;
}
n150_peer_control sPeerControl={{RENKU_N150_PEER_CONTROL,0,reportOps},
	pausePeer,peerHeld,resumePeer,sampleRender};
#endif
n150_platform_report_info sReport={{RENKU_N150_PLATFORM_REPORT_V3,0,reportOps},diagnosticsV3};
n150_platform_report_v4_info sReportV4={{RENKU_N150_PLATFORM_REPORT_V4,0,reportOps},diagnosticsV4};
n150_platform_contract_info sContract={{RENKU_N150_PLATFORM_CONTRACT,B_KEEP_LOADED,ops},
	describe,retain,check,release,translation,diagnostics,diagnosticsV2,latchFailure,scanoutDetail};
}
extern "C" {
module_info* modules[]={&sContract.info,&sReport.info,&sReportV4.info,
#ifdef N150_DESKTOP_SESSION
	&sPeerControl.info,
#ifdef N150_DESKTOP_LIVE_PORTS
	&sRegistration.info,&sIrisTable.info,&sMediaTable.info,
#endif
#endif
	nullptr};
}
