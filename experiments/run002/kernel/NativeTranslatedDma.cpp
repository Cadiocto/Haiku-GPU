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
uint32_t bootCoverageFailure(BootCoverage coverage)
{
	switch (coverage) {
		case BootCoverage::Missing: return N150_FAIL_EFI_MISSING;
		case BootCoverage::Invalid: return N150_FAIL_EFI_INVALID;
		case BootCoverage::WrongScope: return N150_FAIL_WRONG_SCOPE;
		case BootCoverage::DeviceOverlap: return N150_FAIL_DEVICE_OVERLAP;
		case BootCoverage::RmrrMissing: return N150_FAIL_RMRR_MISSING;
		case BootCoverage::ScanoutMissing: return N150_FAIL_SCANOUT_MISSING;
		case BootCoverage::BadScanout: return N150_FAIL_BAD_SCANOUT;
		case BootCoverage::PriorRootMissing: return N150_FAIL_PRIOR_ROOT_NOT_IN_EFI;
		case BootCoverage::PriorRootOverlap: return N150_FAIL_PRIOR_ROOT_OVERLAP;
		case BootCoverage::CoveredOnly: return N150_FAIL_NONE;
	}
	return N150_FAIL_PREDECESSOR_INVALID;
}
uint32_t predecessorFailure(VtdPredecessorFailure failure)
{
	switch (failure) {
		case VtdPredecessorFailure::None: return N150_FAIL_PREDECESSOR_INVALID;
		case VtdPredecessorFailure::InvalidInput:
		case VtdPredecessorFailure::InvalidPage: return N150_FAIL_TABLE_ADDRESS_INVALID;
		case VtdPredecessorFailure::ReadFailed: return N150_FAIL_PREDECESSOR_READ_FAILED;
		case VtdPredecessorFailure::CycleOrAlias: return N150_FAIL_TREE_CYCLE_OR_ALIAS;
		case VtdPredecessorFailure::TooManyPages: return N150_FAIL_TOO_MANY_TABLES;
		case VtdPredecessorFailure::InvalidDepth: return N150_FAIL_TREE_DEPTH_INVALID;
		case VtdPredecessorFailure::RootForeignEntry: return N150_FAIL_ROOT_FOREIGN_ENTRY;
		case VtdPredecessorFailure::RootPointerInvalid: return N150_FAIL_ROOT_POINTER_INVALID;
		case VtdPredecessorFailure::ContextForeignEntry: return N150_FAIL_CONTEXT_FOREIGN_ENTRY;
		case VtdPredecessorFailure::ContextPointerInvalid: return N150_FAIL_CONTEXT_POINTER_INVALID;
		case VtdPredecessorFailure::UnsupportedOldAw: return N150_FAIL_OLD_AW_UNSUPPORTED;
		case VtdPredecessorFailure::ReservedContextBits: return N150_FAIL_CONTEXT_RESERVED_BITS;
		case VtdPredecessorFailure::LargePage: return N150_FAIL_LARGE_PAGE_UNSUPPORTED;
		case VtdPredecessorFailure::InvalidEntry: return N150_FAIL_WALK_ENTRY_INVALID;
		case VtdPredecessorFailure::TreeChanged: return N150_FAIL_TREE_CHANGED;
	}
	return N150_FAIL_PREDECESSOR_INVALID;
}
}
NativeTranslatedDma::NativeTranslatedDma(NativeIdentityBackend& scope, NativeTranslatedHandoff p)
	: fScope(scope), fScopeOps(scope.callbacks()), fHandoff(p), fRegisters(io(this),p.cookie)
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
			auto& d=*static_cast<NativeTranslatedDma*>(c);
			return d.guarded(d.fRecoveryDepth!=0,[&] {
				if (!d.fHandoff.parked(d.fHandoff.cookie,d.epoch())) return false;
				auto* base=static_cast<uint8_t*>(d.fRegistersCpu);
				*reinterpret_cast<volatile uint32_t*>(base+reg)=value;
				return true; // enclosing transition retains custody through ACK
			});
		},[](void* c,uint32_t reg,uint64_t value){
			auto& d=*static_cast<NativeTranslatedDma*>(c);
			return d.guarded(d.fRecoveryDepth!=0,[&] {
				if (!d.fHandoff.parked(d.fHandoff.cookie,d.epoch())) return false;
				auto* base=static_cast<uint8_t*>(d.fRegistersCpu);
				*reinterpret_cast<volatile uint64_t*>(base+reg)=value;
				return true; // enclosing transition retains custody through ACK
			});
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
	const auto reject=[&](uint32_t reason,int32_t status) {
		if (!fPriorReadFailure) {
			fPriorReadFailure=reason;
			fPriorReadNativeStatus=status;
		}
		latchFailure(fPriorReadStage,reason,status);
		return false;
	};
	if (!words || fPriorArea>=0)
		return reject(N150_FAIL_TABLE_ADDRESS_INVALID,B_BAD_VALUE);
	if (!vtdRange(r,UINT64_C(1)<<fHostBits))
		return reject(N150_FAIL_TABLE_ADDRESS_INVALID,B_BAD_VALUE);
	if (!fScope.routeStillHeld(e))
		return reject(N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (vtdOverlap(r,fAperture))
		return reject(N150_FAIL_PRIOR_ROOT_IN_APERTURE,B_NOT_ALLOWED);
	for (size_t i=0;i<fHostCount;++i)
		if (vtdOverlap(r,fHostDenied[i]) && at!=fOriginalRoot)
			return reject(N150_FAIL_PRIOR_ROOT_OVERLAP,B_NOT_ALLOWED);
	// The EFI type is provenance, not a reservation. Loader/BootServices
	// descriptors may be allocator-visible in the pinned EFI path; the
	// platform callback must atomically claim this exact PFN before it is read.
	size_t size=0;
	const auto* item=get_boot_item(N150_EFI_INVENTORY_ITEM,&size);
	if (!item)
		return reject(N150_FAIL_EFI_MISSING,B_ENTRY_NOT_FOUND);
	if (size!=sizeof(n150_efi::Inventory)
		|| reinterpret_cast<uintptr_t>(item)%alignof(n150_efi::Inventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	const auto& inventory=*static_cast<const n150_efi::Inventory*>(item);
	if (!n150_efi::valid(inventory))
		return reject(N150_FAIL_EFI_INVALID,B_BAD_DATA);
	if (!n150_efi::isPredecessorCandidate(inventory,at,r.bytes))
		return reject(N150_FAIL_TABLE_NOT_IN_INVENTORY,B_NOT_ALLOWED);
	if (!fHandoff.reserved(fHandoff.cookie,e,r,fPriorReadStage))
		return reject(N150_FAIL_TABLE_NOT_RESERVED,B_NOT_ALLOWED);
	void* cpu=nullptr;
	fPriorArea=map_physical_memory("n150 reserved predecessor table",at,kGpuPage,
		B_ANY_KERNEL_ADDRESS,B_KERNEL_READ_AREA,&cpu);
	if (fPriorArea<0)
		return reject(N150_FAIL_TABLE_MAP_FAILED,fPriorArea);
	if (!cpu) {
		const bool refused=reject(N150_FAIL_TABLE_MAP_NULL,B_BAD_DATA);
		const status_t cleanup=delete_area(fPriorArea);
		if (cleanup!=B_OK)
			reportCleanup(cleanup);
		else
			fPriorArea=-1;
		return refused;
	}
	if (!fScope.routeStillHeld(e)) {
		const bool refused=reject(N150_FAIL_TABLE_ROUTE_LOST,B_NOT_ALLOWED);
		const status_t cleanup=delete_area(fPriorArea);
		if (cleanup==B_OK) fPriorArea=-1;
		else reportCleanup(cleanup);
		return refused;
	}
	memcpy(words,cpu,kGpuPage);
	const status_t unmapped=delete_area(fPriorArea);
	if (unmapped!=B_OK) {
		const bool refused=reject(N150_FAIL_TABLE_UNMAP_FAILED,unmapped);
		reportCleanup(unmapped);
		return refused;
	}
	fPriorArea=-1;
	if (!fScope.routeStillHeld(e))
		return reject(N150_FAIL_TABLE_ROUTE_LOST,B_NOT_ALLOWED);
	return true;
}
bool NativeTranslatedDma::matchPrior()
{
	if (!fPrior || fPriorLost) {
		latchFailure(N150_FAIL_STAGE_PRIOR_TREE_RECHECK,N150_FAIL_PREDECESSOR_INVALID,
			B_BAD_DATA);
		return false;
	}
	fPriorReadFailure=0;
	fPriorReadNativeStatus=0;
	fPriorReadStage=N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
	VtdPredecessorFailure why=VtdPredecessorFailure::None;
	if (matchVtdPredecessor(*fPrior,priorReader(),fCompare,&why))
		return true;
	// Never resume a translated epoch after provenance or bytes changed,
	// even if a later read matches again.
	fPriorLost=fReady || fImage.fPublished;
	if (!fFirstFailure)
		latchFailure(N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
			fPriorReadFailure ? fPriorReadFailure : predecessorFailure(why),
			fPriorReadNativeStatus ? fPriorReadNativeStatus : B_BAD_DATA);
	return false;
}

void NativeTranslatedDma::latchFailure(uint32_t stage,uint32_t failure,int32_t nativeStatus)
{
	if (!failure || fFirstFailure) return;
	fFirstFailure=failure;
	fFailureStage=stage;
	fNativeStatus=nativeStatus ? nativeStatus : B_BAD_DATA;
	if (fHandoff.failure)
		fHandoff.failure(fHandoff.cookie,fDiagnosticEpoch,stage,failure,fNativeStatus);
}
void NativeTranslatedDma::setDmaState(uint32_t state)
{
	fDmaState=state;
	if (fHandoff.dmaState)
		fHandoff.dmaState(fHandoff.cookie,fDiagnosticEpoch,state);
}
void NativeTranslatedDma::reportCleanup(int32_t status)
{
	if (fHandoff.cleanup)
		fHandoff.cleanup(fHandoff.cookie,fDiagnosticEpoch,status,fDmaState);
}
void NativeTranslatedDma::reportCachePolicy(uint64_t epoch,const CachePolicyDiagnostic& evidence)
{
	if (!fRetained || !fDiagnosticEpoch || epoch!=fDiagnosticEpoch) return;
	if (fHandoff.cachePolicy)
		fHandoff.cachePolicy(fHandoff.cookie,epoch,evidence);
}

bool NativeTranslatedDma::workAllowed()
{
	if (fFirstFailure || !epoch() || !fHandoff.workStatus) return false;
	const auto status=fHandoff.workStatus(fHandoff.cookie,epoch());
	if (status!=B_OK)
		latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_SCANOUT_REVALIDATION,status);
	return status==B_OK;
}

// Entry points are serialized by the resident owner. The depths describe
// nested calls in this session only. Exclusion against external writers
// comes from the platform's epoch pin, never from these local counters.
bool NativeTranslatedDma::enter(uint64_t e,bool recovery)
{
	if (!e || e!=epoch() || !fRetained || fRecoveryLost || !fHandoff.enter || !fHandoff.leave
		|| (!recovery && (fRecoveryDepth || !workAllowed()))) return false;
	if (!fHandoff.enter(fHandoff.cookie,e,recovery)) {
		if (recovery) fRecoveryLost=true;
		(void)workAllowed(); // preserve a more specific provider failure
		latchFailure(recovery ? N150_FAIL_STAGE_CLEANUP : N150_FAIL_STAGE_DMA_TRANSITION,
			N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return false;
	}
	++(recovery ? fRecoveryDepth : fWorkDepth);
	return true;
}

bool NativeTranslatedDma::leave(uint64_t e,bool recovery)
{
	auto& depth=recovery ? fRecoveryDepth : fWorkDepth;
	if (!depth || !e || e!=epoch() || (!recovery && fRecoveryDepth)) return false;
	--depth;
	if (!fHandoff.leave(fHandoff.cookie,e,recovery)) {
		if (recovery) fRecoveryLost=true;
		(void)workAllowed();
		latchFailure(recovery ? N150_FAIL_STAGE_CLEANUP : N150_FAIL_STAGE_DMA_TRANSITION,
			N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return false;
	}
	return recovery ? !fRecoveryLost : workAllowed();
}

bool NativeTranslatedDma::parkForCachePolicy()
{
	const uint64_t e=epoch();
	if (!e || !fRetained || !fReady || fAttached || fParkAttempted
		|| fCacheParkAttempted || fImage.fPublished
		|| (fRegisters.state()!=VtdRegisterLease::Armed
			&& !(fRecoveryDepth && fRegisters.state()==VtdRegisterLease::Restored))
		|| !verify(e) || !fScope.scanoutStillHeld(e) || !matchPrior())
		return false;
	return guarded(fRecoveryDepth!=0,[&] {
		fCacheParkAttempted=true; // partial park needs an explicit resume
		const auto purpose=fRecoveryDepth ? ParkPurpose::CacheRestore : ParkPurpose::Cache;
		if (!fHandoff.park(fHandoff.cookie,e,purpose,nullptr) || !fHandoff.parked(fHandoff.cookie,e))
			return false;
		fCacheParked=true;
		return verify(e) && fScope.scanoutStillHeld(e) && matchPrior()
			&& fHandoff.parked(fHandoff.cookie,e);
	});
}

bool NativeTranslatedDma::cachePolicyParked()
{
	const uint64_t e=fInfo.epoch;
	return e && fReady && fCacheParkAttempted && fCacheParked && !fAttached
		&& (fRegisters.state()==VtdRegisterLease::Armed
			|| (fRecoveryDepth && fRegisters.state()==VtdRegisterLease::Restored))
		&& fScope.routeStillHeld(e) && (fRecoveryDepth || workAllowed())
		&& fHandoff.parked(fHandoff.cookie,e);
}

bool NativeTranslatedDma::unparkAfterCachePolicy()
{
	if (!fCacheParkAttempted) return true;
	const uint64_t e=fInfo.epoch;
	if (!e || !fRetained || !fScope.routeStillHeld(e) || fPriorLost
		|| !guarded(true,[&] { return fHandoff.unpark(fHandoff.cookie,e); })) {
		latchFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		return false;
	}
	fCacheParkAttempted=false;
	fCacheParked=false;
	(void)workAllowed(); // cleanup may succeed despite a comparison failure
	if (!fScope.scanoutStillHeld(e) || !matchPrior() || !verify(e)) {
		fPriorLost=true;
		latchFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_SCANOUT_REVALIDATION,B_NOT_ALLOWED);
		return false;
	}
	return true;
}

bool NativeTranslatedDma::buildPolicy(const NativeScanoutInfo& scan)
{
	const uint64_t limit=UINT64_C(1)<<fHostBits;
	const DmaRange isolated[]{scan.bar0,scan.bar2,scan.ecam,{fInfo.dmar.units[0].mmio,4096},
		{fInfo.dmar.units[1].mmio,4096}};
	const auto add=[&](DmaRange r){
		return protectVtdRange(fHostDenied,fHostCount,r,limit);
	};
	const auto reject=[&](uint32_t code,int32_t status) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,code,status);
		return false;
	};
	const auto retain=[&](DmaRange r){
		if (!vtdRange(r,kVaLimit) || vtdOverlap(r,fAperture))
			return reject(N150_FAIL_INVALID_APERTURE,B_BAD_VALUE);
		for (auto deny: isolated)
			if (vtdOverlap(r,deny))
				return reject(N150_FAIL_MEMORY_POLICY_REJECTED,B_NOT_ALLOWED);
		if (!fHandoff.reserved(fHandoff.cookie,fInfo.epoch,r,N150_FAIL_STAGE_ACQUIRE_POLICY))
			return reject(N150_FAIL_TABLE_NOT_RESERVED,B_NOT_ALLOWED);
		if (!vtdRangeExcluded(r,limit,outsideVmAllocator))
			return reject(N150_FAIL_TABLE_NOT_RESERVED,B_NOT_ALLOWED);
		if (!preserveIdentity(fPreserved,r))
			return reject(N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_DATA);
		return true;
	};
	for (auto r: isolated)
		if (!add(r) || vtdOverlap(r,fAperture))
			return reject(N150_FAIL_INVALID_APERTURE,B_BAD_VALUE);
	const auto rmrr=fInfo.dmar.reserved[0];
	if (!add(scan.stolen) || !add(rmrr) || vtdOverlap(scan.stolen,fAperture))
		return reject(N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_VALUE);
	if (!retain(rmrr)) return false;
	if (fInfo.scanoutCount>58 || !fInfo.scanoutCount || !fInfo.scanoutPages)
		return reject(N150_FAIL_SCANOUT_MISSING,B_BAD_DATA);
	for (size_t i=0;i<fInfo.scanoutCount;++i) {
		const auto r=fInfo.scanoutPages[i];
		if (!add(r)) return reject(N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_VALUE);
		if (!retain(r)) return false;
	}
	if (!validCopyMemoryPolicy({{fHostDenied,fHostCount,limit},
		{fHostDenied,fHostCount,kVaLimit}}))
		return reject(N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_DATA);
	return true;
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
	if (fRetained) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,N150_FAIL_LEASE_BUSY,B_BUSY);
		return DmaLeaseResult::Busy;
	}
	if (!fHandoff.complete()) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,N150_FAIL_HANDOFF_INCOMPLETE,B_NOT_SUPPORTED);
		reportCleanup(B_OK);
		return DmaLeaseResult::Unsupported;
	}
	if (!fScopeOps.retain(fScopeOps.cookie,fInfo)) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,N150_FAIL_IDENTITY_LEASE_REJECTED,
			B_NOT_ALLOWED);
		reportCleanup(B_OK);
		return DmaLeaseResult::Stale;
	}
	fRetained=true;
	fDiagnosticEpoch=fInfo.epoch;
	if (fScope.releaseLost()) {
		latchFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,B_BUSY);
		reportCleanup(B_BUSY);
		return DmaLeaseResult::CleanupPending;
	}
	const auto fail=[&](uint32_t stage,uint32_t reason,int32_t status) {
		latchFailure(stage,reason,status);
		if (release()) return DmaLeaseResult::Stale;
		reportCleanup(B_BUSY);
		return DmaLeaseResult::CleanupPending;
	};
	NativeScanoutInfo scan{};
	const auto e=fInfo.epoch;
	const auto& d=fInfo.dmar;
	if (!e || !fInfo.completeScanout || !fInfo.segmentVerified || fInfo.pciSegment
		|| !fInfo.translationHeld || d.addressBits!=39 || d.unitCount!=2 || d.rangeCount!=1
		|| !d.units[0].endpointN150 || d.units[0].includeAll || !d.units[1].includeAll
		|| d.units[1].endpointN150 || d.units[0].segment || d.units[1].segment)
		return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_PROFILE_INCOMPLETE,B_BAD_DATA);
	if (!fScope.details(e,scan))
		return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!fHandoff.grant(fHandoff.cookie,e,d,scan,fAperture,fHostBits,fDomain))
		return fail(N150_FAIL_STAGE_ACQUIRE_GRANT,N150_FAIL_GRANT_REJECTED,B_NOT_ALLOWED);
	if (fHostBits<39 || fHostBits>d.addressBits)
		return fail(N150_FAIL_STAGE_ACQUIRE_GRANT,N150_FAIL_INVALID_HOST_WINDOW,B_BAD_VALUE);
	if (fDomain<2)
		return fail(N150_FAIL_STAGE_ACQUIRE_GRANT,N150_FAIL_INVALID_DOMAIN,B_BAD_VALUE);
	if (!vtdRange(fAperture,kVaLimit) || fAperture.bytes<32*kGpuPage)
		return fail(N150_FAIL_STAGE_ACQUIRE_GRANT,N150_FAIL_INVALID_APERTURE,B_BAD_VALUE);
	const DmaRange protectedRanges[]{scan.bar0,scan.bar2,scan.stolen,scan.ecam};
	const auto pa=d.units[0].mmio;
	if (!drhdWindow(pa,d,protectedRanges,4))
		return fail(N150_FAIL_STAGE_DRHD_WINDOW,N150_FAIL_DRHD_WINDOW_INVALID,B_BAD_VALUE);
	if (!fScope.routeStillHeld(e))
		return fail(N150_FAIL_STAGE_DRHD_WINDOW,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	const auto* page=vm_lookup_page(pa/B_PAGE_SIZE);
	if (page && page->State()!=PAGE_STATE_UNUSED)
		return fail(N150_FAIL_STAGE_DRHD_WINDOW,N150_FAIL_DRHD_VM_OWNED,B_NOT_ALLOWED);
	record(N150_DRHD);
	fMmio=map_physical_memory("leased dedicated N150 VT-d",pa,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,&fRegistersCpu);
	if (fMmio<0)
		return fail(N150_FAIL_STAGE_DRHD_MAPPING,N150_FAIL_DRHD_MAP_FAILED,fMmio);
	if (!fRegistersCpu)
		return fail(N150_FAIL_STAGE_DRHD_MAPPING,N150_FAIL_DRHD_MAP_NULL,B_BAD_DATA);
	if (!fRegisters.arm(e,fHostBits,fDomain))
		return fail(N150_FAIL_STAGE_DRHD_ARM,N150_FAIL_REGISTER_ARM_REJECTED,B_NOT_ALLOWED);
	// GGTT addresses cannot be treated as host addresses by assumption.
	// Only compare them with VM reservations once the cold remapper is
	// proven off. Recheck around both the policy build and gate confirmation.
	const auto checkCold=[&] {
		if (!fScope.scanoutStillHeld(e))
			return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_SCANOUT_MISMATCH,B_NOT_ALLOWED);
		if (!fRegisters.check(e))
			return fail(N150_FAIL_STAGE_DRHD_ARM,N150_FAIL_REGISTER_ARM_REJECTED,B_NOT_ALLOWED);
		return DmaLeaseResult::Ready;
	};
	auto cold=checkCold();
	if (cold!=DmaLeaseResult::Ready) return cold;
	if (!buildPolicy(scan))
		return fail(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,B_NOT_ALLOWED);
	cold=checkCold();
	if (cold!=DmaLeaseResult::Ready) return cold;
	if (!fHandoff.confirm(fHandoff.cookie,e,scan))
		return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_SCANOUT_REVALIDATION,B_NOT_ALLOWED);
	cold=checkCold();
	if (cold!=DmaLeaseResult::Ready) return cold;
	record(N150_PRIOR);
	// Never supply the prior firmware root as an application/engine page.
	// EFI Reserved/NVS inventory and independent VM reservation are both
	// necessary. Conventional/loader/boot-services memory is never allowed.
	fOriginalRoot=fRegisters.priorRoot();
	const DmaRange prior{fOriginalRoot,kGpuPage};
	const auto coverage=bootCoverage(d,scan,prior.start);
	if (coverage!=BootCoverage::CoveredOnly)
		return fail(N150_FAIL_STAGE_PRIOR_COVERAGE,bootCoverageFailure(coverage),B_NOT_ALLOWED);
	if (!vtdRange(prior,UINT64_C(1)<<fHostBits))
		return fail(N150_FAIL_STAGE_PRIOR_RESERVATION,N150_FAIL_PRIOR_ROOT_INVALID_RANGE,B_BAD_VALUE);
	if (vtdOverlap(prior,fAperture))
		return fail(N150_FAIL_STAGE_PRIOR_RESERVATION,N150_FAIL_PRIOR_ROOT_IN_APERTURE,B_NOT_ALLOWED);
	if (!fHandoff.reserved(fHandoff.cookie,e,prior,N150_FAIL_STAGE_PRIOR_RESERVATION))
		return fail(N150_FAIL_STAGE_PRIOR_RESERVATION,N150_FAIL_PRIOR_ROOT_NOT_RESERVED,B_NOT_ALLOWED);
	if (!protectVtdRange(fHostDenied,fHostCount,prior,UINT64_C(1)<<fHostBits))
		return fail(N150_FAIL_STAGE_PRIOR_EXCLUSION,N150_FAIL_PRIOR_ROOT_EXCLUSION_CAPACITY,B_BAD_VALUE);
	for (size_t i=0;i<fPreserved.count;++i) {
		if (vtdSlContainsPage(fPreserved.maps[i],prior.start))
			return fail(N150_FAIL_STAGE_PRIOR_PRESERVED,N150_FAIL_PRIOR_ROOT_ALREADY_PRESERVED,B_NOT_ALLOWED);
	}
	fPrior=static_cast<VtdPredecessor*>(malloc(sizeof(VtdPredecessor)));
	if (!fPrior)
		return fail(N150_FAIL_STAGE_PRIOR_ALLOCATION,N150_FAIL_PREDECESSOR_ALLOCATION,B_NO_MEMORY);
	fPriorReadFailure=0;
	fPriorReadNativeStatus=0;
	fPriorReadStage=N150_FAIL_STAGE_PRIOR_TABLE_READ;
	VtdPredecessorFailure predecessorWhy=VtdPredecessorFailure::None;
	if (!snapshotVtdPredecessor(prior.start,fHostBits,priorReader(),*fPrior,
			VtdPredecessorCaps{fRegisters.supportedWalks(),
				fRegisters.supportedLargePages(),fRegisters.snoopControl()},&predecessorWhy)) {
#if defined(__HAIKU__)
		// Kernel-only diagnostic. The same translation unit is also built
		// by the POSIX host mock, which has no kernel dprintf facility.
		dprintf("intel_extreme_n150: predecessor decode failure=%u level=%u index=%u\n",
			unsigned(predecessorWhy),unsigned(fPrior->failureLevel),
			unsigned(fPrior->failureIndex));
#endif
		const uint32_t reason=fPriorReadFailure ? fPriorReadFailure : predecessorFailure(predecessorWhy);
		const int32_t status=fPriorReadNativeStatus ? fPriorReadNativeStatus : B_BAD_DATA;
		return fail(fPriorReadFailure ? N150_FAIL_STAGE_PRIOR_TABLE_READ
			: N150_FAIL_STAGE_PRIOR_TREE_DECODE,reason,status);
	}
	if (!matchPrior())
		return fail(N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
			fFirstFailure ? fFirstFailure : N150_FAIL_TREE_CHANGED,
			fNativeStatus ? fNativeStatus : B_BAD_DATA);
	record(N150_ARMED);
	fReady=true;
	return DmaLeaseResult::Ready;
}

uint64_t NativeTranslatedDma::epoch() const { return fReady ? fInfo.epoch:0; }
bool NativeTranslatedDma::verify(uint64_t e)
{
	// Active check() calls quiet() with routeStillHeld() immediately
	// before the first register read and after the last. Do not take
	// an identical third sample directly before the entry check.
	// Keep the pre-activation and post-restore error paths unchanged.
	if (!e || fPriorLost || e!=epoch()) return false;
	if (fRegisters.state()!=VtdRegisterLease::Active && !fScope.routeStillHeld(e))
		return false;
	return fRegisters.check(e);
}
CopyMemoryPolicy NativeTranslatedDma::policy(uint64_t e)
{
	// Retain the same exclusions in device space (conservative), but the
	// physical payload need not live at the IOVA returned to GGTT/PPGTT.
	if (!workAllowed()) return {};
	if (!verify(e)) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return {};
	}
	return {{fHostDenied,fHostCount,UINT64_C(1)<<fHostBits},{fHostDenied,fHostCount,kVaLimit}};
}
bool NativeTranslatedDma::hold()
{
	if (!workAllowed()) return false;
	if (fAttached) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_LEASE_BUSY,B_BUSY);
		return false;
	}
	if (!verify(epoch())) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return false;
	}
	if (fRegisters.state()!=VtdRegisterLease::Armed) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_REGISTER_ARM_REJECTED,B_NOT_ALLOWED);
		return false;
	}
	fPending=fPreserved; fNext=fAperture.start; fAttached=true;
	return true;
}
bool NativeTranslatedDma::map(uint64_t pa,uint64_t& va,bool writable)
{
	if (!workAllowed()) return false;
	if (!fAttached || !verify(epoch()) || fRegisters.state()!=VtdRegisterLease::Armed) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		return false;
	}
	if (!vtdRange({pa,kGpuPage},UINT64_C(1)<<fHostBits)) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_TABLE_ADDRESS_INVALID,B_BAD_VALUE);
		return false;
	}
	if (!fPrior || fPrior->contains(pa)) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,B_NOT_ALLOWED);
		return false;
	}
	for (size_t i=0;i<fHostCount;++i) {
		if (intersectsDmaPage(pa,fHostDenied[i])) {
			latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,B_NOT_ALLOWED);
			return false;
		}
	}
	if (fNext==pa) fNext+=kGpuPage;
	if (fNext>=fAperture.start+fAperture.bytes) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_INVALID_APERTURE,B_BAD_VALUE);
		return false;
	}
	if (!appendVtdPrivate(fPending,fNext,pa,writable?VtdAccess::ReadWrite:VtdAccess::Read)) {
		latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_DATA);
		return false;
	}
	va=fNext; fNext+=kGpuPage;
	return true;
}
bool NativeTranslatedDma::seal()
{
	const auto e=epoch();
	if (!workAllowed()) return false;
	record(N150_TABLES);
	if (!fAttached)
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_MEMORY_POLICY_REJECTED,B_NOT_ALLOWED),false;
	if (!verify(e) || fRegisters.state()!=VtdRegisterLease::Armed)
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED),false;
	if (fPending.count<=fPreserved.count)
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_MEMORY_POLICY_REJECTED,B_BAD_VALUE),false;
	if (!fScope.scanoutStillHeld(e))
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_SCANOUT_REVALIDATION,B_NOT_ALLOWED),false;
	if (!matchPrior()) return false;
	const status_t prepared=fImage.prepare(fPending.maps,fPending.count,fHostBits,fDomain,
		fOriginalRoot,fPrior,fRegisters.selectedWalk(),fHostDenied,fHostCount);
	if (prepared!=B_OK)
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_TABLE_IMAGE_PREPARE,prepared),false;
	if (!syncPinnedVtdTables(fImage.fCpu,fImage.fPages))
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_TABLE_SYNC_FAILED,B_BAD_DATA),false;
	// VM allocation and table sync can take time. Revalidate the retained
	// predecessor after staging, before allowing any remapper write.
	if (fImage.fAw!=fRegisters.selectedWalk()
		|| !fScope.scanoutStillHeld(e))
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_SCANOUT_REVALIDATION,B_BAD_DATA),false;
	if (!matchPrior()) return false;
	// All pins and tables are ready. Stop command processors before the
	// first remapper write. Even a partially completed stop must unwind.
	if (!guarded(false,[&] {
		if (fEntry && fEntry->epoch) {
			// A real seven-word claim, validated after all potentially
			// blocking VM work, is a prerequisite even for the mode store.
			if (!fBeforeSwitch || !fBeforeFree || !fBeforeSwitch(fGuardCookie,e)
				|| !fHandoff.requestLegacy(fHandoff.cookie,e,*fEntry))
				return false;
		}
		fParkAttempted=true;
		return fHandoff.park(fHandoff.cookie,e,ParkPurpose::Activate,nullptr) && fScope.scanoutStillHeld(e)
			&& matchPrior() && verify(e) && fHandoff.parked(fHandoff.cookie,e);
	})) return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,B_NOT_ALLOWED),false;
	if (!workAllowed()) return false;
	// Each store is a nested operation. Keep the outer pin through register
	// readback. A revoked leave after success still owns a live root.
	bool activated=false;
	setDmaState(N150_DMA_ATTEMPTED);
	const bool admitted=guarded(false,[&] {
		// VM allocation, table sync and GT park can all outlast a
		// sample. Recheck under the same pin before touching the root.
		if (fBeforeSwitch && !fBeforeSwitch(fGuardCookie,e)) {
			latchFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_APERTURE_UNAVAILABLE,B_NOT_ALLOWED);
			return false;
		}
		activated=fRegisters.activate(fImage.fRoot,fImage.fAw);
		return activated;
	});
	fImage.fPublished=activated || fRegisters.state()==VtdRegisterLease::Quarantine;
	if (!activated) {
		if (fRegisters.state()==VtdRegisterLease::Quarantine) {
			setDmaState(N150_DMA_QUARANTINED);
			latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_REGISTER_TRANSITION_UNCERTAIN,B_BUSY);
		} else {
			// A refused entry with the remapper still Armed made no store.
			setDmaState(N150_DMA_NOT_STARTED);
			latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_REGISTER_TRANSITION_REFUSED,B_NOT_ALLOWED);
		}
		return false;
	}
	setDmaState(N150_DMA_ACTIVE);
	record(N150_TRANSLATE);
	if (!admitted) return false;
	// Do not admit this mapping to GGTT after loss during activation.
	if (!fScope.scanoutStillHeld(e) || !matchPrior() || !verify(e))
		return latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,
			N150_FAIL_SCANOUT_REVALIDATION,B_NOT_ALLOWED),false;
	// The new root and preserved mappings are verified. Resume engines so
	// the copy job that requested these mappings can actually be submitted.
	// The old root is restored only after a second, explicit all-engine park
	// in drop(), after command retirement.
	if (!guarded(true,[&] { return fHandoff.unpark(fHandoff.cookie,e); })) {
		setDmaState(N150_DMA_QUARANTINED);
		latchFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		return false;
	}
	fParkAttempted=false;
	// If the first comparison failed, drop() must re-park and restore
	// the active root. Never stage the GGTT or issue a command.
	if (!workAllowed()) return false;
	record(N150_ACTIVE);
	return true;
}
// After a confirmed LOAD, take the second park while all seven PTEs,
// private tables, CSB and HWS binding are still intact. No retry may
// reconstruct a successful park from a partial transition.
bool NativeTranslatedDma::beginReturn(const BcsReturn& r)
{
	const uint64_t e=epoch();
	if (fReturnLost || !fRecoveryDepth || !fReady || !fAttached || !fImage.fPublished
		|| fRegisters.state()!=VtdRegisterLease::Active || fDmaState!=N150_DMA_ACTIVE
		|| fParkAttempted || fCacheParkAttempted || !r.valid(e)) return false;
	record(N150_RETURN);
	const bool ok=guarded(true,[&] {
		if (!fScope.scanoutStillHeld(e) || !matchPrior() || !verify(e)) return false;
		fParkAttempted=true;
		return fHandoff.park(fHandoff.cookie,e,ParkPurpose::Restore,&r)
			&& fHandoff.parked(fHandoff.cookie,e) && verify(e)
			&& fScope.scanoutStillHeld(e) && matchPrior()
			&& fHandoff.parked(fHandoff.cookie,e);
	});
	if (!ok) {
		fReturnLost=true;
		latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		setDmaState(N150_DMA_QUARANTINED);
		return false;
	}
	fRetiredPark=true;
	return true;
}

bool NativeTranslatedDma::returnHeld(uint64_t e)
{
	if (!fReturnLost && fRecoveryDepth && !fRecoveryLost && fRetiredPark
		&& fParkAttempted && fAttached && fImage.fPublished && e==epoch()
		&& fHandoff.parked(fHandoff.cookie,e) && verify(e)) return true;
	fReturnLost=true;
	latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
	setDmaState(N150_DMA_QUARANTINED);
	return false;
}

bool NativeTranslatedDma::drop()
{
	if (!fAttached || fPriorLost || fCacheParkAttempted || fReturnLost) return false;
#ifdef N150_DESKTOP_RCS
	if (!fFrames.fRcs.releasable()) return false;
#ifdef N150_DESKTOP_IRIS
	if (fIrisBorrow.peer || !fFrames.fIris.releasable()) return false;
#endif
#endif
#ifdef N150_DESKTOP_VCS
	if (!fFrames.fVcs.releasable()) return false;
#endif
	const bool returning=fImage.fPublished;
	if (!guarded(true,[&] { return restoreMapping(); })
		|| (returning && fBeforeFree && !fBeforeFree(fGuardCookie,epoch()))) {
		fReturnLost=true;
		return false;
	}
	if (fImage.discard()!=B_OK) return false;
#ifdef N150_DESKTOP_SESSION
	// Nothing can be unpinned before confirmed VT-d restore and image deletion.
	if (fFrames.close()!=B_OK) return false;
#endif
	fAttached=false;
	return true;
}

bool NativeTranslatedDma::restoreMapping()
{
	if (fImage.fPublished) {
		if (!fRetiredPark) record(N150_RETURN);
		const uint64_t e=fInfo.epoch;
		if (fRetiredPark) {
			if (!returnHeld(e)) return false;
			// The binder and all seven PTEs are back. Make the initial
			// register image mandatory for parked() through finish().
			if (!fHandoff.park(fHandoff.cookie,e,ParkPurpose::SealReturn,nullptr)
				|| !returnHeld(e)) {
				fReturnLost=true;
				latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
				setDmaState(N150_DMA_QUARANTINED);
				return false;
			}
		}
		// seal() resumes the GT after the new translation root is verified.
		// Quiesce every affected engine again before restoring the predecessor.
		if (!fParkAttempted) {
			if (!fScope.scanoutStillHeld(e) || !matchPrior() || !verify(e)) {
				latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_SCANOUT_REVALIDATION,B_NOT_ALLOWED);
				return false;
			}
			fParkAttempted=true;
			if (!fHandoff.park(fHandoff.cookie,e,ParkPurpose::Restore,nullptr)) {
				setDmaState(N150_DMA_QUARANTINED);
				latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
				return false;
			}
		}
		const bool restored=fHandoff.parked(fHandoff.cookie,e)
			&& fScope.scanoutStillHeld(e) && matchPrior()
			&& guarded(true,[&] { return fRegisters.restore(); });
		// A later failed pin leave, scanout check or STOP release cannot
		// undo an acknowledged root switch and both invalidations.
		if (fRegisters.state()==VtdRegisterLease::Restored) {
			fImage.fPublished=false;
			setDmaState(N150_DMA_RESTORED);
		}
		if (!restored || fImage.fPublished || !fScope.scanoutStillHeld(e)
			|| !matchPrior() || !fRegisters.check(e) || !fHandoff.parked(fHandoff.cookie,e)) {
			if (fImage.fPublished) setDmaState(N150_DMA_QUARANTINED);
			fHandoff.original->reject(BcsOriginal::Vtd,BcsOriginal::Root);
			latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_REGISTER_RESTORE_FAILED,B_BUSY);
			return false;
		}
		record(N150_RESTORED);
	}
	if (fParkAttempted) {
		if (!fScope.routeStillHeld(fInfo.epoch)) {
			latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
			return false;
		}
		if (!fHandoff.unpark(fHandoff.cookie,fInfo.epoch)) {
			if (!fFirstFailure)
				latchFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
			return false;
		}
		fParkAttempted=false;
		fRetiredPark=false;
	}
	(void)workAllowed(); // record a post-retirement mismatch independently
	return true;
}
bool NativeTranslatedDma::release()
{
	const auto cleanupFailure=[&](int32_t status,uint32_t reason) {
		latchFailure(N150_FAIL_STAGE_CLEANUP,reason,status);
		reportCleanup(status);
		return false;
	};
	if (!fRetained) {
		reportCleanup(B_OK);
		return true;
	}
	if (fWorkDepth || fRecoveryDepth || fRecoveryLost)
		return cleanupFailure(B_BUSY,N150_FAIL_CLEANUP_FAILED);
	if (fAttached || fPriorLost || fParkAttempted || fCacheParkAttempted) {
		if (fDmaState==N150_DMA_ACTIVE || fDmaState==N150_DMA_ATTEMPTED)
			setDmaState(N150_DMA_QUARANTINED);
		return cleanupFailure(B_BUSY,N150_FAIL_CLEANUP_FAILED);
	}
	fReady=false;
	if (!fRegisters.release()) {
		if (fRegisters.state()==VtdRegisterLease::Quarantine
			|| fRegisters.state()==VtdRegisterLease::Active)
			setDmaState(N150_DMA_QUARANTINED);
		return cleanupFailure(B_BUSY,N150_FAIL_CLEANUP_FAILED);
	}
	if (fPriorArea>=0) {
		const status_t status=delete_area(fPriorArea);
		if (status!=B_OK) return cleanupFailure(status,N150_FAIL_CLEANUP_FAILED);
		fPriorArea=-1;
	}
	free(fPrior); fPrior=nullptr; fOriginalRoot=0;
	if (fMmio>=0) {
		const status_t status=delete_area(fMmio);
		if (status!=B_OK) return cleanupFailure(status,N150_FAIL_CLEANUP_FAILED);
	}
	fMmio=-1; fRegistersCpu=nullptr;
	if (!fScopeOps.release(fScopeOps.cookie,fInfo.epoch))
		return cleanupFailure(B_BUSY,N150_FAIL_PLATFORM_RELEASE_FAILED);
	reportCleanup(B_OK);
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
			return d.fAttached && d.fRegisters.state()==VtdRegisterLease::Active
				&& d.verify(d.epoch()) && !d.fRecoveryLost && (d.fRecoveryDepth || d.workAllowed());
		},[](void* c){return static_cast<NativeTranslatedDma*>(c)->seal();},
		[](void* c,uint64_t pa,uint64_t& va,bool writable){
			return static_cast<NativeTranslatedDma*>(c)->map(pa,va,writable);
		}
#ifdef N150_DESKTOP_SESSION
		,[](void* c,PinnedCopyMemory& m,unsigned pat) {
			auto& route=*static_cast<NativeTranslatedDma*>(c);
			return route.fFrames.extend(route,m,pat);
		}
#endif
	};
}
}
