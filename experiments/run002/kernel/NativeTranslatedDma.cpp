// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeTranslatedDma.h"
#include "NativeCache.h"
#include "BootReservationCheck.h"
#include "VtdReservedRange.h"
#include "ProbePolicy.h"

namespace n150_copy {
namespace {
bool outsideVmAllocator(uint64_t at)
{
	const auto* page=vm_lookup_page(at/B_PAGE_SIZE);
	return !page || page->State()==PAGE_STATE_UNUSED;
}
}
NativeTranslatedDma::NativeTranslatedDma(NativeIdentityBackend& scope, NativeTranslatedHandoff p)
	: fScope(scope), fScopeOps(scope.callbacks()), fHandoff(p), fRegisters(io(this))
{
}
VtdRegisterIo NativeTranslatedDma::io(NativeTranslatedDma* self)
{
	return {self,[](void* c,uint64_t e){
			auto& p=*static_cast<NativeTranslatedDma*>(c);
			// Fast custody checks during the register transaction. Full scanout
			// PTE checks occur before and after the activation and rollback.
			return p.fMmio>=0 && p.fScope.routeStillHeld(e);
		},[](void* c,uint64_t e){
			auto& p=*static_cast<NativeTranslatedDma*>(c);
			return p.fHandoff.parked(p.fHandoff.cookie,e);
		},[](void* c,uint32_t reg){
			auto* base=static_cast<NativeTranslatedDma*>(c)->fRegistersCpu;
			return *reinterpret_cast<volatile uint32_t*>(static_cast<uint8_t*>(base)+reg);
		},[](void* c,uint32_t reg){
			auto* base=static_cast<NativeTranslatedDma*>(c)->fRegistersCpu;
			return *reinterpret_cast<volatile uint64_t*>(static_cast<uint8_t*>(base)+reg);
		},[](void* c,uint32_t reg,uint32_t value){
			auto* base=static_cast<NativeTranslatedDma*>(c)->fRegistersCpu;
			*reinterpret_cast<volatile uint32_t*>(static_cast<uint8_t*>(base)+reg)=value;
			return true;
		},[](void* c,uint32_t reg,uint64_t value){
			auto* base=static_cast<NativeTranslatedDma*>(c)->fRegistersCpu;
			*reinterpret_cast<volatile uint64_t*>(static_cast<uint8_t*>(base)+reg)=value;
			return true;
		},[](void*){ return uint64_t(system_time()); },[](void*){ snooze(1); }};
}

VtdOldRead NativeTranslatedDma::priorReader()
{
	return {this,[](void* c,uint64_t pa,uint64_t* words) {
		return static_cast<NativeTranslatedDma*>(c)->readPrior(pa,words);
	}};
}
bool NativeTranslatedDma::readPrior(uint64_t at,uint64_t* words)
{
	const uint64_t e=fInfo.epoch;
	const DmaRange r{at,kGpuPage};
	if (!words || fPriorArea>=0 || !vtdRange(r,UINT64_C(1)<<fHostBits)
		|| !fScope.routeStillHeld(e) || vtdOverlap(r,fAperture))
		return false;
	for (size_t i=0;i<fHostCount;++i)
		if (vtdOverlap(r,fHostDenied[i]) && at!=fOriginalRoot) return false;
	// Never follow a pointer from old tables into active RAM, a BAR, or an
	// unclassified address. Independent platform retention is also mandatory.
	size_t size=0;
	const auto* item=get_boot_item(N150_EFI_INVENTORY_ITEM,&size);
	if (!item || size!=sizeof(n150_efi::Inventory)
		|| reinterpret_cast<uintptr_t>(item)%alignof(n150_efi::Inventory)
		|| n150_efi::classify(*static_cast<const n150_efi::Inventory*>(item),at,r.bytes)==n150_efi::kUnknown
		|| !fHandoff.reserved(fHandoff.cookie,e,r)) return false;
	if (!outsideVmAllocator(at)) return false;
	void* cpu=nullptr;
	fPriorArea=map_physical_memory("n150 reserved predecessor table",at,kGpuPage,
		B_ANY_KERNEL_ADDRESS,B_KERNEL_READ_AREA,&cpu);
	if (fPriorArea<0) return false;
	const bool available=cpu && fScope.routeStillHeld(e);
	if (available)
		memcpy(words,cpu,kGpuPage);
	if (delete_area(fPriorArea)!=B_OK) return false;
	fPriorArea=-1;
	return available && fScope.routeStillHeld(e);
}
bool NativeTranslatedDma::matchPrior()
{
	if (!fPrior || fPriorLost)
		return false;
	if (matchVtdPredecessor(*fPrior,priorReader(),fCompare))
		return true;
	// Never resume a translated epoch after provenance or bytes changed,
	// even if a later read matches again.
	fPriorLost=fReady || fImage.fPublished;
	return false;
}

bool NativeTranslatedDma::buildPolicy(const NativeScanoutInfo& scan)
{
	const uint64_t limit=UINT64_C(1)<<fHostBits;
	const DmaRange isolated[]{scan.bar0,scan.bar2,scan.ecam,{fInfo.dmar.units[0].mmio,4096},
		{fInfo.dmar.units[1].mmio,4096}};
	const auto add=[&](DmaRange r){
		return protectVtdRange(fHostDenied,fHostCount,r,limit);
	};
	const auto retain=[&](DmaRange r){
		if (!vtdRange(r,kVaLimit) || vtdOverlap(r,fAperture)) return false;
		for (auto deny: isolated) if (vtdOverlap(r,deny)) return false;
		return fHandoff.reserved(fHandoff.cookie,fInfo.epoch,r)
			&& vtdRangeExcluded(r,limit,outsideVmAllocator)
			&& preserveIdentity(fPreserved,r);
	};
	for (auto r: isolated)
		if (!add(r) || vtdOverlap(r,fAperture)) return false;
	const auto rmrr=fInfo.dmar.reserved[0];
	if (!add(scan.stolen) || !add(rmrr) || vtdOverlap(scan.stolen,fAperture)
		|| !retain(rmrr)) return false;
	if (fInfo.scanoutCount>58 || !fInfo.scanoutCount || !fInfo.scanoutPages)
		return false;
	for (size_t i=0;i<fInfo.scanoutCount;++i) {
		const auto r=fInfo.scanoutPages[i];
		if (!add(r) || !retain(r)) return false;
	}
	return validCopyMemoryPolicy({{fHostDenied,fHostCount,limit},
		{fHostDenied,fHostCount,kVaLimit}});
}

void NativeTranslatedDma::record(n150_phase phase)
{
	// A validated tree has its context page in slot 1, entry 00:02.0.
	const bool decoded=phase==N150_ARMED && fPrior && fPrior->count;
	const uint32_t old=decoded && fPrior->count>=2
		? uint32_t(fPrior->pages[1].words[33]&7) : 0;
	fHandoff.record(fHandoff.cookie,fInfo.epoch,phase,fRegisters.capability(),
		fRegisters.extendedCapability(),old,uint32_t(fRegisters.selectedWalk()));
}

DmaLeaseResult NativeTranslatedDma::acquire()
{
	if (fRetained) return DmaLeaseResult::Busy;
	if (!fHandoff.complete())
		return DmaLeaseResult::Unsupported;
	if (!fScopeOps.retain(fScopeOps.cookie,fInfo)) return DmaLeaseResult::Unsupported;
	fRetained=true;
	const auto fail=[&](){ return release()?DmaLeaseResult::Stale:DmaLeaseResult::CleanupPending; };
	NativeScanoutInfo scan{};
	const auto e=fInfo.epoch;
	const auto& d=fInfo.dmar;
	if (!e || !fInfo.completeScanout || !fInfo.segmentVerified || fInfo.pciSegment
		|| !fInfo.translationHeld || d.addressBits!=39 || d.unitCount!=2 || d.rangeCount!=1
		|| !d.units[0].endpointN150 || d.units[0].includeAll || !d.units[1].includeAll
		|| d.units[1].endpointN150 || d.units[0].segment || d.units[1].segment
		|| !fScope.details(e,scan)
		|| !fHandoff.grant(fHandoff.cookie,e,d,scan,fAperture,fHostBits,fDomain)
		|| fHostBits<39 || fHostBits>d.addressBits || fDomain<2
		|| !vtdRange(fAperture,kVaLimit) || fAperture.bytes<32*kGpuPage
		|| !buildPolicy(scan)) return fail();
	const DmaRange protectedRanges[]{scan.bar0,scan.bar2,scan.stolen,scan.ecam};
	const auto pa=d.units[0].mmio;
	if (!drhdWindow(pa,d,protectedRanges,4) || !fScope.routeStillHeld(e)) return fail();
	const auto* page=vm_lookup_page(pa/B_PAGE_SIZE);
	if (page && page->State()!=PAGE_STATE_UNUSED) return fail();
	record(N150_DRHD);
	fMmio=map_physical_memory("leased dedicated N150 VT-d",pa,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,&fRegistersCpu);
	if (fMmio<0 || !fRegistersCpu || !fRegisters.arm(e,fHostBits,fDomain)) {
		record(N150_DRHD);
		return fail();
	}
	record(N150_PRIOR);
	// Never supply the prior firmware root as an application/engine page
	// or a newly synthesized table. The boot owner protects all deeper
	// old tables; independently block the exact RTADDR page we observed.
	fOriginalRoot=fRegisters.priorRoot();
	const DmaRange prior{fOriginalRoot,kGpuPage};
	// EFI inventory is a necessary cross-check, never the custody grant.
	if (bootCoverage(d,scan,prior.start)!=BootCoverage::CoveredOnly
		|| vtdOverlap(prior,fAperture)
		|| !fHandoff.reserved(fHandoff.cookie,e,prior)
		|| !protectVtdRange(fHostDenied,fHostCount,prior,UINT64_C(1)<<fHostBits))
		return fail();
	for (size_t i=0;i<fPreserved.count;++i)
		if (vtdSlContainsPage(fPreserved.maps[i],prior.start)) return fail();
	fPrior=static_cast<VtdPredecessor*>(malloc(sizeof(VtdPredecessor)));
	if (!fPrior || !snapshotVtdPredecessor(prior.start,fHostBits,priorReader(),*fPrior,
			fRegisters.supportedWalks())
		|| !matchPrior()) return fail();
	record(N150_ARMED);
	fReady=true;
	return DmaLeaseResult::Ready;
}

uint64_t NativeTranslatedDma::epoch() const { return fReady ? fInfo.epoch:0; }
bool NativeTranslatedDma::verify(uint64_t e)
{
	return e && !fPriorLost && e==epoch() && fScope.routeStillHeld(e) && fRegisters.check(e);
}
CopyMemoryPolicy NativeTranslatedDma::policy(uint64_t e)
{
	// Retain the same exclusions in device space (conservative), but the
	// physical payload need not live at the IOVA returned to GGTT/PPGTT.
	if (!verify(e)) return {};
	return {{fHostDenied,fHostCount,UINT64_C(1)<<fHostBits},{fHostDenied,fHostCount,kVaLimit}};
}
bool NativeTranslatedDma::hold()
{
	if (fAttached || !verify(epoch()) || fRegisters.state()!=VtdRegisterLease::Armed) return false;
	fPending=fPreserved; fNext=fAperture.start; fAttached=true;
	return true;
}
bool NativeTranslatedDma::map(uint64_t pa,uint64_t& va,bool writable)
{
	if (!fAttached || !verify(epoch()) || fRegisters.state()!=VtdRegisterLease::Armed
		|| !vtdRange({pa,kGpuPage},UINT64_C(1)<<fHostBits) || !fPrior || fPrior->contains(pa)) return false;
	for (size_t i=0;i<fHostCount;++i)
		if (intersectsDmaPage(pa,fHostDenied[i])) return false;
	if (fNext==pa) fNext+=kGpuPage;
	if (fNext>=fAperture.start+fAperture.bytes || !appendVtdPrivate(fPending,fNext,pa,writable?VtdAccess::ReadWrite:VtdAccess::Read))
		return false;
	va=fNext; fNext+=kGpuPage;
	return true;
}
bool NativeTranslatedDma::seal()
{
	const auto e=epoch();
	record(N150_TABLES);
	if (!fAttached || !verify(e) || fRegisters.state()!=VtdRegisterLease::Armed
		|| fPending.count<=fPreserved.count || !fScope.scanoutStillHeld(e)
		|| !matchPrior()
		|| fImage.prepare(fPending.maps,fPending.count,fHostBits,fDomain,fOriginalRoot,fPrior,
			fRegisters.selectedWalk())!=B_OK
		|| !syncPinnedVtdTables(fImage.fCpu,fImage.fPages)) return false;
	// VM allocation and table sync can take time. Revalidate the retained
	// predecessor after staging, before allowing any remapper write.
	if (fImage.fAw!=fRegisters.selectedWalk()
		|| !fScope.scanoutStillHeld(e) || !matchPrior()) return false;
	// All pins and tables are ready. Stop command processors before the
	// first remapper write. Even a partially completed stop must unwind.
	fParkAttempted=true;
	if (!fHandoff.park(fHandoff.cookie,e) || !fScope.scanoutStillHeld(e)
		|| !matchPrior() || !verify(e) || !fHandoff.parked(fHandoff.cookie,e)) return false;
	record(N150_TRANSLATE);
	const bool activated=fRegisters.activate(fImage.fRoot,fImage.fAw);
	// A refused or partially executed command is not a revocation proof.
	fImage.fPublished=activated || fRegisters.state()==VtdRegisterLease::Quarantine;
	// Do not admit this mapping to GGTT after loss during activation.
	if (!activated || !fScope.scanoutStillHeld(e) || !matchPrior() || !verify(e)) return false;
	record(N150_ACTIVE);
	return true;
}
bool NativeTranslatedDma::drop()
{
	if (!fAttached || fPriorLost) return false;
	if (fImage.fPublished) {
		record(N150_RETURN);
		const uint64_t e=fInfo.epoch;
		// Keep both sets of pages pinned if the predecessor changed during
		// restore, even when RTADDR and TES now look like the initial state.
		if (!fScope.scanoutStillHeld(e) || !matchPrior() || !fRegisters.restore()
			|| !fScope.scanoutStillHeld(e) || !matchPrior() || !fRegisters.check(e))
			return false;
		fImage.fPublished=false;
		record(N150_RESTORED);
	}
	if (fParkAttempted) {
		if (!fScope.routeStillHeld(fInfo.epoch)
			|| !fHandoff.unpark(fHandoff.cookie,fInfo.epoch)) return false;
		fParkAttempted=false;
	}
	if (fImage.discard()!=B_OK) return false;
	fAttached=false;
	return true;
}
bool NativeTranslatedDma::release()
{
	if (!fRetained) return true;
	fReady=false;
	if (fAttached || fPriorLost || !fRegisters.release()) return false;
	if (fPriorArea>=0 && delete_area(fPriorArea)!=B_OK) return false;
	fPriorArea=-1;
	free(fPrior); fPrior=nullptr; fOriginalRoot=0;
	if (fMmio>=0 && delete_area(fMmio)!=B_OK) return false;
	fMmio=-1; fRegistersCpu=nullptr;
	if (!fScopeOps.release(fScopeOps.cookie,fInfo.epoch)) return false;
	fRetained=false; fInfo={}; fHostCount=0; fPending={}; fPreserved={};
	return true;
}
DmaOwner NativeTranslatedDma::callbacks()
{
	return {this,[](void* c){return static_cast<NativeTranslatedDma*>(c)->hold();},
		[](void* c,uint64_t pa,uint64_t& va){return static_cast<NativeTranslatedDma*>(c)->map(pa,va,true);},
		[](void* c){return static_cast<NativeTranslatedDma*>(c)->drop();},
		[](void* c){
			auto& d=*static_cast<NativeTranslatedDma*>(c);
			return d.fAttached && d.fRegisters.state()==VtdRegisterLease::Active && d.verify(d.epoch());
		},[](void* c){return static_cast<NativeTranslatedDma*>(c)->seal();},
		[](void* c,uint64_t pa,uint64_t& va,bool writable){
			return static_cast<NativeTranslatedDma*>(c)->map(pa,va,writable);
		}};
}
}
