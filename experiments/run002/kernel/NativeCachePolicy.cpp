// SPDX-License-Identifier: MIT
// Alder Lake-N / Gen12 global cache-table lifecycle.
// Register table and programming semantics follow Linux i915 at
// a79543c10b2022bbe6bc557a4c2f945f3b959e9e:
// gt/intel_mocs.c, gt/intel_gt_regs.h, gt/intel_gtt.c,
// gt/intel_gtt.h and intel_uncore.c. ADL-N uses the Gen12 (<12.55)
// path: 0x4000-0x51ff is GT forcewake; 0xb000-0xb3ff is render
// forcewake; GEN9_LNCFCMOCS is plain uncore MMIO here, not XEHP MCR.
// This native implementation snapshots and restores firmware state; it
// writes only while the platform callback proves every affected engine parked.
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeCachePolicy.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
namespace {
constexpr uint64_t kMocsPageOffset=0x4000;
constexpr uint64_t kL3ccPageOffset=0xb000;
constexpr unsigned kGlobalMocsCount=64;
constexpr unsigned kPrivatePatCount=8;
constexpr unsigned kL3ccCount=32;
constexpr unsigned kPatRegisterBase=0x800/4;
constexpr unsigned kL3ccRegisterBase=0x20/4;
constexpr uint32_t kExpectedMocs3=0x05;
constexpr uint32_t kExpectedPat[8]={3,1,2,0,3,3,3,3};
constexpr uint32_t kExpectedL3ccPair1=UINT32_C(0x00100030);

struct Gen12MocsEntry {
	uint32_t control;
	uint16_t l3cc;
};

// Gen12 default/unused entries resolve to table entry 2. The explicit
// entries below are the common Gen12 table used by i915 for ADL-N.
// MOCS entries 62/63 are reserved hardware entries and are still programmed.
Gen12MocsEntry gen12MocsEntry(unsigned index)
{
	switch (index) {
		case 2: return {0x00000037,0x0030};
		case 3: return {0x00000005,0x0010};
		case 4: return {0x00000005,0x0030};
		case 5: return {0x00000037,0x0010};
		case 6: return {0x00000017,0x0010};
		case 7: return {0x00000017,0x0030};
		case 8: return {0x00000027,0x0010};
		case 9: return {0x00000027,0x0030};
		case 10: return {0x00000077,0x0010};
		case 11: return {0x00000077,0x0030};
		case 12: return {0x00000057,0x0010};
		case 13: return {0x00000057,0x0030};
		case 14: return {0x00000067,0x0010};
		case 15: return {0x00000067,0x0030};
		case 16: return {0x00004005,0x0010};
		case 17: return {0x00004005,0x0030};
		case 18: return {0x00060037,0x0030};
		case 19: return {0x00000737,0x0030};
		case 20: return {0x00000337,0x0030};
		case 21: return {0x00000137,0x0030};
		case 22: return {0x000003b7,0x0030};
		case 23: return {0x000007b7,0x0030};
		case 48: return {0x00000037,0x0030};
		case 49: return {0x00000005,0x0030};
		case 50: return {0x00000037,0x0010};
		case 51: return {0x00000005,0x0010};
		case 60: return {0x00000037,0x0010};
		case 61: return {0x00000005,0x0030};
		case 62: return {0x00000037,0x0010};
		case 63: return {0x00000037,0x0010};
		default: return {0x00000037,0x0030}; // unused_entries_index = 2
	}
}

uint32_t gen12L3ccPair(unsigned pair)
{
	const Gen12MocsEntry low=gen12MocsEntry(pair*2);
	const Gen12MocsEntry high=gen12MocsEntry(pair*2+1);
	return uint32_t(low.l3cc)|(uint32_t(high.l3cc)<<16);
}
}

void NativeCachePolicy::publish() const
{
	if (fOwner.diagnostic)
		fOwner.diagnostic(fOwner.cookie,fEpoch,fDiagnostic);
}

bool NativeCachePolicy::held(uint64_t epoch)
{
	const bool ok=fOwner.held && fOwner.held(fOwner.cookie,epoch);
	fDiagnostic.ownerState=ok ? CACHE_OWNER_HELD : CACHE_OWNER_LOST;
	fDiagnostic.validFlags|=CACHE_VALID_OWNER_CHECK;
	publish();
	return ok;
}

bool NativeCachePolicy::pageState(uint64_t at,bool& found,uint32_t& state)
{
	if (fOwner.io.pageState) {
		fOwner.io.pageState(fOwner.io.cookie,at,found,state);
		return true;
	}
	const auto* backing=vm_lookup_page(at/B_PAGE_SIZE);
	found=backing!=nullptr;
	state=found ? uint32_t(backing->State()) : uint32_t(PAGE_STATE_UNUSED);
	return true;
}

int32_t NativeCachePolicy::mapArea(const char* name,uint64_t at,void** view)
{
	const unsigned protection=B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA;
	if (fOwner.io.map)
		return fOwner.io.map(fOwner.io.cookie,name,at,B_PAGE_SIZE,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,protection,view);
	return map_physical_memory(name,at,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,protection,view);
}

int32_t NativeCachePolicy::unmapArea(int32_t area)
{
	if (fOwner.io.unmap) return fOwner.io.unmap(fOwner.io.cookie,area);
	return delete_area(area);
}

uint32_t NativeCachePolicy::read32(const volatile uint32_t* view,unsigned index) const
{
	return fOwner.io.read32
		? fOwner.io.read32(fOwner.io.cookie,view,index) : view[index];
}

bool NativeCachePolicy::write32(volatile uint32_t* view,unsigned index,uint32_t value,
	bool recovery)
{
	if (!view || !fEpoch || !held(fEpoch) || !fOwner.quiesced
		|| !fOwner.quiesced(fOwner.cookie,fEpoch)
		|| !fOwner.enter || !fOwner.leave
		|| !fOwner.enter(fOwner.cookie,fEpoch,recovery)) return false;
	// enter() can observe new platform state. Check STOP and the
	// shared fault again inside this exact pin, before any store.
	if (!fOwner.quiesced(fOwner.cookie,fEpoch)) {
		if (!fOwner.leave(fOwner.cookie,fEpoch,recovery)) fLost=true;
		return false;
	}
	// Admission is now pinned through the posted read. Refusal above has
	// incurred no restore obligation. An ambiguous store below has.
	if (!recovery) {
		++fAttempted;
		fLastPosted=value;
	}
	asm volatile("mfence" ::: "memory");
	const bool written=fOwner.io.write32
		? fOwner.io.write32(fOwner.io.cookie,view,index,value)
		: (view[index]=value,true);
	bool matched=false;
	if (!written || !held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)) {
		// The attempted slot is still checked under a recovery pin on close.
		matched=false;
	} else {
		asm volatile("mfence" ::: "memory");
		const uint32_t posted=read32(view,index);
		asm volatile("mfence" ::: "memory");
		if (!recovery) fLastPosted=posted;
		matched=posted==value;
	}
	return fOwner.leave(fOwner.cookie,fEpoch,recovery) && matched;
}

bool NativeCachePolicy::quiesce()
{
	if (fQuiesceAttempted)
		return fOwner.quiesced && fOwner.quiesced(fOwner.cookie,fEpoch);
	if (!fOwner.quiesce || !fOwner.quiesced || !fOwner.unquiesce)
		return false;
	fQuiesceAttempted=true; // a partial park must be unwound by close()
	if (!fOwner.quiesce(fOwner.cookie,fEpoch)) return false;
	fQuiesced=fOwner.quiesced(fOwner.cookie,fEpoch);
	return fQuiesced;
}

bool NativeCachePolicy::resume()
{
	if (!fQuiesceAttempted) return true;
	if (!fOwner.unquiesce || !fOwner.unquiesce(fOwner.cookie,fEpoch))
		return false;
	fQuiesceAttempted=false;
	fQuiesced=false;
	return true;
}

bool NativeCachePolicy::snapshotTables()
{
	if (!fView[0] || !fView[1] || !held(fEpoch)
		|| !fOwner.quiesced || !fOwner.quiesced(fOwner.cookie,fEpoch)) return false;
	const auto* global=static_cast<const volatile uint32_t*>(fView[0]);
	const auto* l3=static_cast<const volatile uint32_t*>(fView[1]);
	for (unsigned i=0;i<kGlobalMocsCount;++i) {
		fSavedMocs[i]=read32(global,i);
		if (fSavedMocs[i]==UINT32_MAX) return false;
	}
	for (unsigned i=0;i<kPrivatePatCount;++i) {
		fSavedPat[i]=read32(global,kPatRegisterBase+i);
		if (fSavedPat[i]==UINT32_MAX) return false;
	}
	for (unsigned i=0;i<kL3ccCount;++i) {
		fSavedL3[i]=read32(l3,kL3ccRegisterBase+i);
		if (fSavedL3[i]==UINT32_MAX) return false;
	}
	// Check the entire original table twice before the first write.
	// An unstable owner image cannot serve as rollback evidence.
	if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)) return false;
	asm volatile("mfence" ::: "memory");
	for (unsigned i=0;i<kGlobalMocsCount;++i)
		if (read32(global,i)!=fSavedMocs[i]) return false;
	for (unsigned i=0;i<kPrivatePatCount;++i)
		if (read32(global,kPatRegisterBase+i)!=fSavedPat[i]) return false;
	for (unsigned i=0;i<kL3ccCount;++i)
		if (read32(l3,kL3ccRegisterBase+i)!=fSavedL3[i]) return false;
	fSnapshotValid=true;
	return held(fEpoch) && fOwner.quiesced(fOwner.cookie,fEpoch);
}

bool NativeCachePolicy::programTables()
{
	if (!fSnapshotValid || !fView[0] || !fView[1]
		|| !fOwner.quiesced || !fOwner.quiesced(fOwner.cookie,fEpoch)) return false;
	auto* global=static_cast<volatile uint32_t*>(fView[0]);
	auto* l3=static_cast<volatile uint32_t*>(fView[1]);
	for (unsigned i=0;i<kGlobalMocsCount;++i) {
		const auto entry=gen12MocsEntry(i);
		if (!write32(global,i,entry.control)) return false;
	}
	for (unsigned i=0;i<kL3ccCount;++i)
		if (!write32(l3,kL3ccRegisterBase+i,gen12L3ccPair(i))) return false;
	for (unsigned i=0;i<kPrivatePatCount;++i)
		if (!write32(global,kPatRegisterBase+i,kExpectedPat[i])) return false;

	// Full-table readback after the last posted write. No partial success is
	// accepted, even when the candidate's small subset happens to match.
	for (unsigned i=0;i<kGlobalMocsCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(global,i)!=gen12MocsEntry(i).control) return false;
	for (unsigned i=0;i<kL3ccCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(l3,kL3ccRegisterBase+i)!=gen12L3ccPair(i))
			return false;
	for (unsigned i=0;i<kPrivatePatCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(global,kPatRegisterBase+i)!=kExpectedPat[i])
			return false;
	return held(fEpoch) && fOwner.quiesced(fOwner.cookie,fEpoch);
}

bool NativeCachePolicy::restoreTables()
{
	if (!fSnapshotValid || !fAttempted || !fView[0] || !fView[1]
		|| !fOwner.quiesced || !fOwner.quiesced(fOwner.cookie,fEpoch)) return false;
	auto* global=static_cast<volatile uint32_t*>(fView[0]);
	auto* l3=static_cast<volatile uint32_t*>(fView[1]);
	// Reverse only the attempted prefix. A refused write may have posted
	// anyway. Check under continued custody and never overwrite later drift.
	const unsigned attempted=fAttempted;
	while (fAttempted) {
		const unsigned i=fAttempted-1;
		volatile uint32_t* view=global;
		unsigned index=i;
		uint32_t saved,expected;
		if (i<kGlobalMocsCount) {
			saved=fSavedMocs[i];
			expected=gen12MocsEntry(i).control;
		} else if (i<kGlobalMocsCount+kL3ccCount) {
			const unsigned pair=i-kGlobalMocsCount;
			view=l3;
			index=kL3ccRegisterBase+pair;
			saved=fSavedL3[pair];
			expected=gen12L3ccPair(pair);
		} else {
			const unsigned pat=i-kGlobalMocsCount-kL3ccCount;
			index=kPatRegisterBase+pat;
			saved=fSavedPat[pat];
			expected=kExpectedPat[pat];
		}
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)) return false;
		const uint32_t current=read32(view,index);
		if (current==UINT32_MAX) return false;
		if (current!=saved) {
			if (current!=expected && !(fAttempted==attempted && current==fLastPosted))
				return false;
			if (!write32(view,index,saved,true)) return false;
		}
		--fAttempted;
	}
	// Include untouched and already-restored words in the final check.
	for (unsigned i=0;i<kGlobalMocsCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(global,i)!=fSavedMocs[i]) return false;
	for (unsigned i=0;i<kL3ccCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(l3,kL3ccRegisterBase+i)!=fSavedL3[i])
			return false;
	for (unsigned i=0;i<kPrivatePatCount;++i)
		if (!held(fEpoch) || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| read32(global,kPatRegisterBase+i)!=fSavedPat[i])
			return false;
	return held(fEpoch) && fOwner.quiesced(fOwner.cookie,fEpoch);
}

void NativeCachePolicy::fail(uint32_t reason,uint32_t item,uint32_t stage,int32_t status)
{
	// First cache-policy cause is immutable. Cleanup records its own status.
	if (fDiagnostic.reason==CACHE_POLICY_NONE) {
		fDiagnostic.reason=reason;
		fDiagnostic.item=item;
		fDiagnostic.stage=stage;
		fDiagnostic.nativeStatus=status ? status : B_BAD_DATA;
	}
	publish();
}

void NativeCachePolicy::cleanupResult(int32_t status)
{
	fDiagnostic.validFlags|=CACHE_VALID_CLEANUP_ATTEMPTED;
	fDiagnostic.cleanupStatus=status;
	if (status==B_OK) {
		fDiagnostic.validFlags|=CACHE_VALID_CLEANUP_COMPLETE;
	} else {
		if (fDiagnostic.cleanupFirstError==CACHE_POLICY_STATUS_UNSET)
			fDiagnostic.cleanupFirstError=status;
		if (fDiagnostic.reason==CACHE_POLICY_NONE) {
			fDiagnostic.reason=CACHE_POLICY_CLEANUP_FAILED;
			fDiagnostic.stage=CACHE_STAGE_CLEANUP;
			fDiagnostic.item=CACHE_ITEM_NONE;
			fDiagnostic.nativeStatus=status;
		}
	}
	publish();
}

void NativeCachePolicy::diagnoseWords(const BcsCacheWords& a,const BcsCacheWords& b,
	unsigned selected)
{
	if (a.globalMocs3!=b.globalMocs3) {
		fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
		fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
		fail(CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3,CACHE_ITEM_MOCS3,CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		return;
	}
	if (a.globalMocs3!=kExpectedMocs3) {
		fail(CACHE_POLICY_MOCS3_MISMATCH,CACHE_ITEM_MOCS3,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	for (unsigned p=0;p<4;++p) {
		if (a.pat[p]!=b.pat[p]) {
			fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
			fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
			fail(CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX,CACHE_ITEM_PAT0+p,
				CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
			return;
		}
		if (a.pat[p]!=kExpectedPat[p]) {
			fail(CACHE_POLICY_PAT_TABLE_MISMATCH,CACHE_ITEM_PAT_TABLE,
				CACHE_STAGE_POLICY,B_NOT_ALLOWED);
			return;
		}
	}
	if (a.l3Pair!=b.l3Pair) {
		fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
		fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
		fail(CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3,CACHE_ITEM_L3CC3,CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		return;
	}
	if (a.l3Pair!=kExpectedL3ccPair1) {
		fail(CACHE_POLICY_L3CC_MISMATCH,CACHE_ITEM_L3CC3,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	if (selected!=3) {
		fail(CACHE_POLICY_SELECTED_PAT_UNUSABLE,CACHE_ITEM_PAT3,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	fDiagnostic.sampleStability=CACHE_SAMPLE_STABLE;
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
}

int32_t NativeCachePolicy::open(uint64_t epoch,DmaRange bar)
{
	if (fEpoch || fLost || fAreas[0]>=0 || fAreas[1]>=0) {
		fail(CACHE_POLICY_SESSION_BUSY,CACHE_ITEM_NONE,CACHE_STAGE_OPEN_VALIDATE,B_BUSY);
		return B_BUSY;
	}
	fDiagnostic=CachePolicyDiagnostic{};
	fPat=kInvalidBcsPat;
	fSeen=false;
	fSnapshotValid=false;
	fAttempted=0;
	fQuiesceAttempted=false;
	fQuiesced=false;
	if (!epoch) {
		fail(CACHE_POLICY_INVALID_EPOCH,CACHE_ITEM_EPOCH,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK);
		return B_NOT_ALLOWED;
	}
	fDiagnostic.validFlags|=CACHE_VALID_EPOCH;
	fEpoch=epoch;
	if (!fOwner.held) {
		fail(CACHE_POLICY_OWNER_CALLBACK_MISSING,CACHE_ITEM_OWNER,
			CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK);
		return B_NOT_ALLOWED;
	}
	if (!held(epoch)) {
		fail(CACHE_POLICY_OWNER_NOT_HELD,CACHE_ITEM_OWNER,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK);
		return B_NOT_ALLOWED;
	}
	if (!bar.start) {
		fail(CACHE_POLICY_BAR_BASE_ZERO,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK); fEpoch=0; return B_NOT_ALLOWED;
	}
	if (bar.start&(kGen12BarBytes-1)) {
		fail(CACHE_POLICY_BAR_ALIGNMENT,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK); fEpoch=0; return B_NOT_ALLOWED;
	}
	if (bar.bytes!=kGen12BarBytes) {
		fail(CACHE_POLICY_BAR_SIZE,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK); fEpoch=0; return B_NOT_ALLOWED;
	}
	if (bar.start>kVaLimit-bar.bytes) {
		fail(CACHE_POLICY_BAR_RANGE,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		cleanupResult(B_OK); fEpoch=0; return B_NOT_ALLOWED;
	}
	fDiagnostic.validFlags|=CACHE_VALID_BAR;
	publish();

	const uint64_t pageOffsets[]{kMocsPageOffset,kL3ccPageOffset};
	for (unsigned i=0;i<2;++i) {
		const uint64_t at=bar.start+pageOffsets[i];
		bool found=false;
		uint32_t state=PAGE_STATE_UNUSED;
		if (!pageState(at,found,state)) {
			fail(i==0 ? CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT
				: CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC,
				i==0 ? CACHE_ITEM_VM_MOCS_PAT : CACHE_ITEM_VM_L3CC,
				i==0 ? CACHE_STAGE_VM_MOCS_PAT : CACHE_STAGE_VM_L3CC,B_BAD_DATA);
			return B_BAD_DATA;
		}
		if (i==0) {
			fDiagnostic.vmStateMocsPat=found ? state : UINT32_MAX;
			fDiagnostic.validFlags|=CACHE_VALID_VM_MOCS_PAT;
		} else {
			fDiagnostic.vmStateL3cc=found ? state : UINT32_MAX;
			fDiagnostic.validFlags|=CACHE_VALID_VM_L3CC;
		}
		publish();
		if (found && state!=PAGE_STATE_UNUSED) {
			fail(i==0 ? CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT
				: CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC,
				i==0 ? CACHE_ITEM_VM_MOCS_PAT : CACHE_ITEM_VM_L3CC,
				i==0 ? CACHE_STAGE_VM_MOCS_PAT : CACHE_STAGE_VM_L3CC,B_NOT_ALLOWED);
			return B_NOT_ALLOWED;
		}
		if (!held(epoch)) {
			fail(i==0 ? CACHE_POLICY_OWNER_LOST_BEFORE_MAP_MOCS_PAT
				: CACHE_POLICY_OWNER_LOST_BEFORE_MAP_L3CC,
				CACHE_ITEM_OWNER,i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,
				B_NOT_ALLOWED);
			return B_NOT_ALLOWED;
		}
		const auto name=i==0 ? "n150 leased MOCS/PAT UC read-write"
			: "n150 leased L3CC UC read-write";
		fAreas[i]=mapArea(name,at,&fView[i]);
		if (i==0) {
			fDiagnostic.mapMocsPatStatus=fAreas[i]<0 ? fAreas[i] : B_OK;
			fDiagnostic.validFlags|=CACHE_VALID_MAP_MOCS_PAT;
		} else {
			fDiagnostic.mapL3ccStatus=fAreas[i]<0 ? fAreas[i] : B_OK;
			fDiagnostic.validFlags|=CACHE_VALID_MAP_L3CC;
		}
		publish();
		if (fAreas[i]<0) {
			fail(i==0 ? CACHE_POLICY_MAP_MOCS_PAT_FAILED : CACHE_POLICY_MAP_L3CC_FAILED,
				i==0 ? CACHE_ITEM_MAP_MOCS_PAT : CACHE_ITEM_MAP_L3CC,
				i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,fAreas[i]);
			return fAreas[i];
		}
		if (i==0) {
			if (fView[i]) fDiagnostic.validFlags|=CACHE_VALID_VIEW_MOCS_PAT;
		} else {
			if (fView[i]) fDiagnostic.validFlags|=CACHE_VALID_VIEW_L3CC;
		}
		publish();
		if (!fView[i]) {
			fail(i==0 ? CACHE_POLICY_MAP_MOCS_PAT_NULL : CACHE_POLICY_MAP_L3CC_NULL,
				i==0 ? CACHE_ITEM_VIEW_MOCS_PAT : CACHE_ITEM_VIEW_L3CC,
				i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,B_BAD_DATA);
			return B_BAD_DATA;
		}
		if (!held(epoch)) {
			fail(i==0 ? CACHE_POLICY_OWNER_LOST_AFTER_MAP_MOCS_PAT
				: CACHE_POLICY_OWNER_LOST_AFTER_MAP_L3CC,
				CACHE_ITEM_OWNER,i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,
				B_NOT_ALLOWED);
			return B_NOT_ALLOWED;
		}
	}

	// The whole park and snapshot stay pinned. Every new table store also
	// needs its own admission so a pending revoke can stop the next word.
	const bool entered=fOwner.enter && fOwner.leave && fOwner.enter(fOwner.cookie,epoch,false);
	bool programmed=false;
	int32_t status=B_BUSY;
	if (entered) {
		if (quiesce()) {
			if (!snapshotTables()) status=B_BAD_DATA;
			else if (!programTables()) status=B_BAD_DATA;
			else if (!resume()) fLost=true; // uncertain restart, keep all resources
			else programmed=true;
		}
		if (!fOwner.leave(fOwner.cookie,epoch,false)) {
			programmed=false;
			status=B_NOT_ALLOWED;
		}
	}
	// A refused park, a revoke during programming and a failing comparison
	// all veto opening. Keep the provider's first cause across rollback.
	const int32_t cause=fOwner.primary ? fOwner.primary(fOwner.cookie) : B_OK;
	if (cause!=B_OK || !programmed) {
		if (cause!=B_OK) status=cause;
		if (!cause && status==B_BAD_DATA)
			fail(CACHE_POLICY_TABLE_INIT_FAILED,CACHE_ITEM_TABLES,CACHE_STAGE_POLICY,status);
		else
			fail(CACHE_POLICY_QUIESCE_FAILED,CACHE_ITEM_OWNER,CACHE_STAGE_POLICY,status);
		return status;
	}
	fDiagnostic.validFlags|=CACHE_VALID_TABLES_READY;
	publish();

	if (!live(epoch)) {
		fail(CACHE_POLICY_LIVE_STATE_LOST,CACHE_ITEM_NONE,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return B_NOT_ALLOWED;
	}
	fDiagnostic.validFlags|=CACHE_VALID_OPEN_COMPLETE;
	publish();
	return B_OK;
}

bool NativeCachePolicy::live(uint64_t epoch)
{
	// A later stable sample cannot erase a failed initial sample.
	if (fDiagnostic.reason!=CACHE_POLICY_NONE) return false;
	if (!epoch || epoch!=fEpoch) {
		fail(CACHE_POLICY_LIVE_EPOCH_INVALID,CACHE_ITEM_EPOCH,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return false;
	}
	if (fLost) {
		fail(CACHE_POLICY_LIVE_STATE_LOST,CACHE_ITEM_NONE,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return false;
	}
	if (!(fDiagnostic.validFlags&CACHE_VALID_TABLES_READY)) {
		fail(CACHE_POLICY_TABLE_INIT_FAILED,CACHE_ITEM_TABLES,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return false;
	}
	if (!fView[0]) {
		fail(CACHE_POLICY_VIEW_MOCS_PAT_NULL,CACHE_ITEM_VIEW_MOCS_PAT,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return false;
	}
	if (!fView[1]) {
		fail(CACHE_POLICY_VIEW_L3CC_NULL,CACHE_ITEM_VIEW_L3CC,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
		return false;
	}
	if (!held(epoch)) {
		fail(CACHE_POLICY_OWNER_LOST_BEFORE_SAMPLE,CACHE_ITEM_OWNER_AFTER_SAMPLE,
			CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		fLost=fSeen;
		return false;
	}
	const auto* p=static_cast<const volatile uint32_t*>(fView[0]);
	const auto* l3=static_cast<const volatile uint32_t*>(fView[1]);
	const auto read=[&]() -> BcsCacheWords {
		return {read32(p,3),{read32(p,kPatRegisterBase),read32(p,kPatRegisterBase+1),
			read32(p,kPatRegisterBase+2),read32(p,kPatRegisterBase+3)},
			read32(l3,kL3ccRegisterBase+1)};
	};
	const auto a=read(),b=read();
	auto& first=fDiagnostic.samples[0];
	auto& second=fDiagnostic.samples[1];
	first={a.globalMocs3,{a.pat[0],a.pat[1],a.pat[2],a.pat[3]},a.l3Pair};
	second={b.globalMocs3,{b.pat[0],b.pat[1],b.pat[2],b.pat[3]},b.l3Pair};
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE0|CACHE_VALID_SAMPLE1;
	fDiagnostic.sampleStability=CACHE_SAMPLE_STABLE;
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
	const unsigned selected=fSeen ? fPat : a.select(b);
	fDiagnostic.selectedPat=selected==kInvalidBcsPat ? UINT32_MAX : selected;
	if (selected!=kInvalidBcsPat) fDiagnostic.validFlags|=CACHE_VALID_SELECTED_PAT;
	publish();
	if (!a.usable(selected) || !b.usable(selected)) {
		diagnoseWords(a,b,selected);
		fLost=fSeen;
		return false;
	}
	fDiagnostic.sampleStability=CACHE_SAMPLE_STABLE;
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
	if (!held(epoch)) {
		fail(CACHE_POLICY_OWNER_LOST_AFTER_SAMPLE,CACHE_ITEM_OWNER_AFTER_SAMPLE,
			CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		fLost=fSeen;
		return false;
	}
	fPat=selected;
	fSeen=true;
	publish();
	return true;
}

#ifdef N150_DESKTOP_VCS
// i915 gt/intel_gt_regs.h GEN12_VD0_AUX_INV, gt/gen8_engine_cs.c
// gen12_emit_aux_table_inv: the full register is polled for zero.
// Read only, on the already owned GT page. No AUX request or new map.
bool NativeCachePolicy::observeVd0(uint64_t e,Vd0CacheObservation& out) const
{
	out={};
	const auto held=[&] {
		return e && e==fEpoch && fSeen && !fLost && !fQuiesced && fPat<4
			&& fView[0] && fView[1] && fOwner.held && fOwner.held(fOwner.cookie,e);
	};
	if (!held()) return false;
	const auto* gt=static_cast<const volatile uint32_t*>(fView[0]);
	const auto* l3=static_cast<const volatile uint32_t*>(fView[1]);
	Vd0CacheObservation sample{};
	sample.pat=fPat;
	for (unsigned i=0;i<2;++i) {
		sample.words[i]={read32(gt,3),{read32(gt,kPatRegisterBase),read32(gt,kPatRegisterBase+1),
			read32(gt,kPatRegisterBase+2),read32(gt,kPatRegisterBase+3)},read32(l3,kL3ccRegisterBase+1)};
		sample.aux[i]=read32(gt,(0x4218-kMocsPageOffset)/4);
		if (!held()) return false;
	}
	out=sample;
	return true;
}
#endif

bool NativeCachePolicy::privatePat(uint64_t epoch,unsigned& index)
{
	if (!fOwner.enter || !fOwner.leave || !fOwner.enter(fOwner.cookie,epoch,false))
		return false;
	const bool usable=live(epoch);
	if (!fOwner.leave(fOwner.cookie,epoch,false) || !usable) return false;
	index=fPat;
	return true;
}

bool NativeCachePolicy::recover()
{
	if (fAttempted) {
		if (!fQuiesceAttempted && !quiesce()) return false;
		if (!fOwner.quiesced || !fOwner.quiesced(fOwner.cookie,fEpoch)
			|| !restoreTables()) return false;
	}
	return resume();
}

int32_t NativeCachePolicy::close()
{
	if (!fEpoch && !fLost && fAreas[0]<0 && fAreas[1]<0) return B_OK;
	if (!fLost && (fAttempted || fQuiesceAttempted)) {
		// No work admission is required for rollback, but recovery custody
		// must be proved again even if an earlier park never resumed.
		if (!fOwner.enter || !fOwner.leave || !fOwner.enter(fOwner.cookie,fEpoch,true))
			fLost=true;
		else {
			const bool restored=recover();
			fLost=!fOwner.leave(fOwner.cookie,fEpoch,true) || !restored;
		}
	}
	if (fLost) {
		cleanupResult(B_BUSY);
		return B_BUSY;
	}
	for (unsigned n=2;n>0;--n) {
		const auto slot=n-1;
		if (fAreas[slot]>=0) {
			const auto status=unmapArea(fAreas[slot]);
			if (status!=B_OK) {
				cleanupResult(status);
				return B_BUSY;
			}
		}
		fAreas[slot]=-1;
		fView[slot]=nullptr;
	}
	// Keep the exact owner epoch until the cleanup result has been published.
	cleanupResult(B_OK);
	fEpoch=0;
	fPat=kInvalidBcsPat;
	fSeen=false;
	fSnapshotValid=false;
	fAttempted=0;
	return B_OK;
}
}
