// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeIdentityBackend.h"
#include "N150DmarProfile.h"
#include "ProbePolicy.h"
#include "Run002DmarSnapshot.h"

namespace n150_copy {
IdentityBackend NativeIdentityBackend::callbacks()
{
	return {this,
		[](void* c,IdentityInventory& out) { return static_cast<NativeIdentityBackend*>(c)->retain(out); },
		[](void* c,uint64_t epoch,const DmarLayout& d,DrhdObservation* samples,size_t count) {
			return static_cast<NativeIdentityBackend*>(c)->sample(epoch,d,samples,count);
		},
		[](void* c,uint64_t epoch) { return static_cast<NativeIdentityBackend*>(c)->release(epoch); }};
}
bool NativeIdentityBackend::retain(IdentityInventory& out)
{
	if (fPutLost || fEpoch || fDisplay || !fOwner.hold || !fOwner.live || !fOwner.drop) return false;
	n150_dmar_snapshot_module_info* acpi=nullptr;
	if (get_module(RENKU_N150_DMAR_MODULE,reinterpret_cast<module_info**>(&acpi))!=B_OK)
		return false;
	auto* table=static_cast<uint8_t*>(malloc(RENKU_N150_DMAR_CAPACITY));
	size_t actual=0;
	const bool parsed=table && acpi->snapshot(table,RENKU_N150_DMAR_CAPACITY,&actual)==B_OK
		&& decodeN150DmarV2(table,actual,0,fDmar)
		&& fDmar.unitCount==2 && assessIdentityDma(fDmar,nullptr,0)==IdentityDma::UnknownStatus;
	free(table);
	if (put_module(RENKU_N150_DMAR_MODULE)!=B_OK) {
		// Incomplete inventory means cleanup only. Never fabricate an epoch.
		fPutLost=true; out={};
		return true;
	}
	if (!parsed || get_module(RENKU_N150_DISPLAY_OWNER,
			reinterpret_cast<module_info**>(&fDisplay))!=B_OK) return false;
	if (fDisplay->hold_display(&fEpoch)!=B_OK) {
		if (put_module(RENKU_N150_DISPLAY_OWNER)!=B_OK) {
			fPutLost=true; out={};
			return true;
		}
		fDisplay=nullptr;
		return false;
	}
	// Once retained, even a failed acquire stays visible to IdentityDmaOwner
	// for ordered release. Only a complete record may become Ready.
	out={};
	out.epoch=fEpoch;
	if (fDisplay->scanout(fEpoch,&fScanout)!=B_OK
		|| !fOwner.hold(fOwner.cookie,fEpoch,fDmar,fScanout)) return true;
	fVtdHeld=true;
	const DmaRange protectedRanges[]{fScanout.bar0,fScanout.bar2,fScanout.stolen};
	for (unsigned i=0;i<2;++i) {
		const auto at=fDmar.units[i].mmio;
		if (!drhdWindow(at,fDmar,protectedRanges,3)) return true;
		const auto* page=vm_lookup_page(at/B_PAGE_SIZE);
		if ((page && page->State()!=PAGE_STATE_UNUSED) || !fOwner.live(fOwner.cookie,fEpoch)
			|| !fDisplay->check_display(fEpoch)) return true;
		fAreas[i]=map_physical_memory("n150 leased VT-d status UC",at,B_PAGE_SIZE,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fRegisters[i]);
		if (fAreas[i]<0 || !fRegisters[i]) return true;
	}
	if (!scanoutStillHeld(fEpoch)) return true;
	out={fDmar,fScanout.bar0,fScanout.bar2,fScanout.stolen,fScanout.backing.physical,
		fScanout.backing.runs,fEpoch,0,true,true,true};
	return true;
}
bool NativeIdentityBackend::sample(uint64_t epoch,const DmarLayout& d,DrhdObservation* a,size_t n)
{
	if (!fVtdHeld || !epoch || epoch!=fEpoch || !a || n!=2 || d.unitCount!=2
		|| !fOwner.live(fOwner.cookie,epoch) || !fDisplay->check_display(epoch)) return false;
	for (unsigned i=0;i<2;++i) {
		if (!fRegisters[i] || d.units[i].mmio!=fDmar.units[i].mmio) return false;
		const auto* r=static_cast<const volatile uint32_t*>(fRegisters[i]);
		const auto read=[&]() -> VtdSnapshot {
			const auto v=r[0],lo=r[2],hi=r[3],elo=r[4],ehi=r[5],st=r[7];
			return {v,st,uint64_t(lo)|(uint64_t(hi)<<32),uint64_t(elo)|(uint64_t(ehi)<<32)};
		};
		const auto x=read(), y=read();
		if (!stableVtd(x,y)) return false;
		a[i]={d.units[i].mmio,y.status,true};
	}
	return fOwner.live(fOwner.cookie,epoch) && fDisplay->check_display(epoch);
}
bool NativeIdentityBackend::scanoutStillHeld(uint64_t epoch,GgttSpan* active)
{
	NativeScanoutInfo live{};
	if (!epoch || epoch!=fEpoch || !fDisplay || !fVtdHeld || !fOwner.live(fOwner.cookie,epoch)
		|| fDisplay->scanout(epoch,&live)!=B_OK || !sameNativeScanout(live,fScanout)
		|| !fOwner.live(fOwner.cookie,epoch)) return false;
	if (active) *active=live.active;
	return true;
}
bool NativeIdentityBackend::release(uint64_t epoch)
{
	if (!epoch || epoch!=fEpoch || !fDisplay || fPutLost) return false;
	for (unsigned n=2;n>0;--n) {
		const unsigned i=n-1;
		if (fAreas[i]>=0 && delete_area(fAreas[i])!=B_OK) return false;
		fAreas[i]=-1; fRegisters[i]=nullptr;
	}
	if (fVtdHeld && !fOwner.drop(fOwner.cookie,epoch)) return false;
	fVtdHeld=false;
	if (fDisplay->release_display(epoch,true)!=B_OK) return false;
	if (put_module(RENKU_N150_DISPLAY_OWNER)!=B_OK) {
		// release_display already returned the lease. Do not release twice.
		fPutLost=true;
		return false;
	}
	fDisplay=nullptr; fEpoch=0; fScanout={}; fDmar={};
	return true;
}
}
