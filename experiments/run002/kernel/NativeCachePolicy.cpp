// SPDX-License-Identifier: MIT
// Strict read-only Gen12 cache-policy qualification. No MOCS/PAT/L3CC writes.
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeCachePolicy.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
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
	if (fOwner.io.map)
		return fOwner.io.map(fOwner.io.cookie,name,at,B_PAGE_SIZE,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,view);
	return map_physical_memory(name,at,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,view);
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
	if (a.globalMocs3!=5) {
		fail(CACHE_POLICY_MOCS3_MISMATCH,CACHE_ITEM_MOCS3,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	if (a.pat[0]!=b.pat[0]) {
		fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
		fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
		fail(CACHE_POLICY_SAMPLE_UNSTABLE_PAT0,CACHE_ITEM_PAT0,CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		return;
	}
	if (a.pat[0]!=3) {
		fail(CACHE_POLICY_PAT0_MISMATCH,CACHE_ITEM_PAT0,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	const uint32_t l3a=a.l3Pair==UINT32_MAX ? UINT32_MAX : a.l3Pair>>16;
	const uint32_t l3b=b.l3Pair==UINT32_MAX ? UINT32_MAX : b.l3Pair>>16;
	if (l3a!=l3b) {
		fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
		fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
		fail(CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3,CACHE_ITEM_L3CC3,CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		return;
	}
	if (l3a!=0x10) {
		fail(CACHE_POLICY_L3CC_MISMATCH,CACHE_ITEM_L3CC3,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	for (unsigned p=1;p<kInvalidBcsPat;++p) {
		if (a.pat[p]!=b.pat[p]) {
			fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
			fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
			fail(CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX,CACHE_ITEM_PAT1+p-1,
				CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
			return;
		}
	}
	if (selected>0 && selected<kInvalidBcsPat) {
		fail(CACHE_POLICY_SELECTED_PAT_UNUSABLE,CACHE_ITEM_PAT1+selected-1,
			CACHE_STAGE_POLICY,B_NOT_ALLOWED);
		return;
	}
	uint32_t maskA=0,maskB=0;
	for (unsigned p=1;p<kInvalidBcsPat;++p) {
		if (a.pat[p]==0) maskA|=1u<<p;
		if (b.pat[p]==0) maskB|=1u<<p;
	}
	if (maskA!=maskB) {
		fDiagnostic.sampleStability=CACHE_SAMPLE_UNSTABLE;
		fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
		fail(CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX,CACHE_ITEM_NONE,
			CACHE_STAGE_SAMPLE,B_NOT_ALLOWED);
		return;
	}
	fDiagnostic.sampleStability=CACHE_SAMPLE_STABLE;
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE_STABILITY;
	fail(CACHE_POLICY_NO_COMMON_PAT,CACHE_ITEM_NONE,CACHE_STAGE_POLICY,B_NOT_ALLOWED);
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
		const auto status=close(); return status==B_OK ? B_NOT_ALLOWED : B_BUSY;
	}
	if (bar.start&(kGen12BarBytes-1)) {
		fail(CACHE_POLICY_BAR_ALIGNMENT,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		const auto status=close(); return status==B_OK ? B_NOT_ALLOWED : B_BUSY;
	}
	if (bar.bytes!=kGen12BarBytes) {
		fail(CACHE_POLICY_BAR_SIZE,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		const auto status=close(); return status==B_OK ? B_NOT_ALLOWED : B_BUSY;
	}
	if (bar.start>kVaLimit-bar.bytes) {
		fail(CACHE_POLICY_BAR_RANGE,CACHE_ITEM_BAR,CACHE_STAGE_OPEN_VALIDATE,B_NOT_ALLOWED);
		const auto status=close(); return status==B_OK ? B_NOT_ALLOWED : B_BUSY;
	}
	fDiagnostic.validFlags|=CACHE_VALID_BAR;
	publish();

	const auto failAndClose=[&](uint32_t reason,uint32_t item,uint32_t stage,int32_t native) {
		fail(reason,item,stage,native);
		return close()==B_OK ? native : B_BUSY;
	};
	constexpr uint64_t pageOffsets[]{0x4000,0xb000};
	for (unsigned i=0;i<2;++i) {
		const uint64_t at=bar.start+pageOffsets[i];
		bool found=false;
		uint32_t state=PAGE_STATE_UNUSED;
		if (!pageState(at,found,state)) return failAndClose(
			i==0 ? CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT
				: CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC,
			i==0 ? CACHE_ITEM_VM_MOCS_PAT : CACHE_ITEM_VM_L3CC,
			i==0 ? CACHE_STAGE_VM_MOCS_PAT : CACHE_STAGE_VM_L3CC,B_BAD_DATA);
		if (i==0) {
			fDiagnostic.vmStateMocsPat=found ? state : UINT32_MAX;
			fDiagnostic.validFlags|=CACHE_VALID_VM_MOCS_PAT;
		} else {
			fDiagnostic.vmStateL3cc=found ? state : UINT32_MAX;
			fDiagnostic.validFlags|=CACHE_VALID_VM_L3CC;
		}
		publish();
		if (found && state!=PAGE_STATE_UNUSED)
			return failAndClose(i==0 ? CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT
				: CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC,
				i==0 ? CACHE_ITEM_VM_MOCS_PAT : CACHE_ITEM_VM_L3CC,
				i==0 ? CACHE_STAGE_VM_MOCS_PAT : CACHE_STAGE_VM_L3CC,B_NOT_ALLOWED);
		if (!held(epoch))
			return failAndClose(i==0 ? CACHE_POLICY_OWNER_LOST_BEFORE_MAP_MOCS_PAT
				: CACHE_POLICY_OWNER_LOST_BEFORE_MAP_L3CC,
				CACHE_ITEM_OWNER,i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,
				B_NOT_ALLOWED);
		const auto name=i==0 ? "n150 leased MOCS/PAT UC read-only"
			: "n150 leased L3CC UC read-only";
		fAreas[i]=mapArea(name,at,&fView[i]);
		if (i==0) {
			fDiagnostic.mapMocsPatStatus=fAreas[i]<0 ? fAreas[i] : B_OK;
			fDiagnostic.validFlags|=CACHE_VALID_MAP_MOCS_PAT;
		} else {
			fDiagnostic.mapL3ccStatus=fAreas[i]<0 ? fAreas[i] : B_OK;
			fDiagnostic.validFlags|=CACHE_VALID_MAP_L3CC;
		}
		publish();
		if (fAreas[i]<0)
			return failAndClose(i==0 ? CACHE_POLICY_MAP_MOCS_PAT_FAILED
				: CACHE_POLICY_MAP_L3CC_FAILED,
				i==0 ? CACHE_ITEM_MAP_MOCS_PAT : CACHE_ITEM_MAP_L3CC,
				i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,fAreas[i]);
		if (i==0) {
			if (fView[i]) fDiagnostic.validFlags|=CACHE_VALID_VIEW_MOCS_PAT;
		} else {
			if (fView[i]) fDiagnostic.validFlags|=CACHE_VALID_VIEW_L3CC;
		}
		publish();
		if (!fView[i])
			return failAndClose(i==0 ? CACHE_POLICY_MAP_MOCS_PAT_NULL
				: CACHE_POLICY_MAP_L3CC_NULL,
				i==0 ? CACHE_ITEM_VIEW_MOCS_PAT : CACHE_ITEM_VIEW_L3CC,
				i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,B_BAD_DATA);
		if (!held(epoch))
			return failAndClose(i==0 ? CACHE_POLICY_OWNER_LOST_AFTER_MAP_MOCS_PAT
				: CACHE_POLICY_OWNER_LOST_AFTER_MAP_L3CC,
				CACHE_ITEM_OWNER,i==0 ? CACHE_STAGE_MAP_MOCS_PAT : CACHE_STAGE_MAP_L3CC,
				B_NOT_ALLOWED);
	}
	if (!live(epoch))
		return failAndClose(CACHE_POLICY_LIVE_STATE_LOST,CACHE_ITEM_NONE,
			CACHE_STAGE_LIVE_VALIDATE,B_NOT_ALLOWED);
	fDiagnostic.validFlags|=CACHE_VALID_OPEN_COMPLETE;
	publish();
	return B_OK;
}

bool NativeCachePolicy::live(uint64_t epoch)
{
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
		return {read32(p,3),{read32(p,0x800/4),read32(p,0x804/4),
			read32(p,0x808/4),read32(p,0x80c/4)},read32(l3,0x24/4)};
	};
	const auto a=read(),b=read();
	auto& first=fDiagnostic.samples[0];
	auto& second=fDiagnostic.samples[1];
	first={a.globalMocs3,{a.pat[0],a.pat[1],a.pat[2],a.pat[3]},a.l3Pair};
	second={b.globalMocs3,{b.pat[0],b.pat[1],b.pat[2],b.pat[3]},b.l3Pair};
	fDiagnostic.validFlags|=CACHE_VALID_SAMPLE0|CACHE_VALID_SAMPLE1;
	// Equal samples are the default; diagnoseWords changes this to UNSTABLE
	// only when a predicate-relevant word differs between the two reads.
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
bool NativeCachePolicy::privatePat(uint64_t epoch,unsigned& index)
{
	if (!live(epoch)) return false;
	index=fPat;
	return true;
}

int32_t NativeCachePolicy::close()
{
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
	// Keep the exact owner epoch until the cleanup result has been
	// published to Platform46d4. The owner callback validates this epoch.
	cleanupResult(B_OK);
	fEpoch=0; fPat=kInvalidBcsPat; fSeen=false;
	return B_OK;
}
}
