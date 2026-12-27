// SPDX-License-Identifier: MIT
// Production V4 cache-report state and handoff contract tests.
#include "../experiments/run002/kernel/NativeTranslatedDma.h"
#include "../experiments/run002/kernel/CachePolicyReportState.h"
#include "../experiments/run002/DmaSession.h"
#include <assert.h>
#include <stdio.h>

using namespace n150_copy;

namespace {
bool grant(void*,uint64_t,const DmarLayout&,const NativeScanoutInfo&,
	DmaRange&,unsigned&,uint16_t&) { return true; }
bool parked(void*,uint64_t) { return true; }
bool reserved(void*,uint64_t,DmaRange,uint32_t) { return true; }
bool transition(void*,uint64_t) { return true; }
void record(void*,uint64_t,n150_phase,uint64_t,uint64_t,uint32_t,uint32_t) {}
void failure(void*,uint64_t,uint32_t,uint32_t,int32_t) {}
void dmaState(void*,uint64_t,uint32_t) {}
void cleanup(void*,uint64_t,int32_t,uint32_t) {}
void cachePolicy(void*,uint64_t,const CachePolicyDiagnostic&) {}

bool holdPage(void*) { return true; }
bool mapPage(void*,uint64_t,uint64_t& out) { out=0x1000; return true; }
bool dropPages(void*) { return true; }
bool stillUsable(void*) { return true; }

struct DmaSessionOwner {
	uint64_t lastEpoch=0;
	CachePolicyDiagnostic lastEvidence{};
	DmaLeaseResult acquire() { return DmaLeaseResult::Ready; }
	uint64_t epoch() const { return 0x1122334455667788ULL; }
	bool verify(uint64_t e) const { return e==epoch(); }
	CopyMemoryPolicy policy(uint64_t) const { return {}; }
	bool release() { return true; }
	bool parkForCachePolicy() { return true; }
	bool cachePolicyParked() { return true; }
	bool unparkAfterCachePolicy() { return true; }
	bool inRecovery=false,active=false;
	bool enter(uint64_t e,bool recovery) {
		if (active || e!=epoch()) return false;
		active=true; inRecovery=recovery; return true;
	}
	bool leave(uint64_t e,bool recovery) {
		if (!active || e!=epoch() || recovery!=inRecovery) return false;
		active=false; return true;
	}
	int32_t nativeStatus() const { return 0; }
	void reportCleanup(int32_t) {}
	void reportFailure(uint32_t,uint32_t,int32_t) {}
	void reportCachePolicy(uint64_t e,const CachePolicyDiagnostic& d)
	{
		lastEpoch=e; lastEvidence=d;
	}
	DmaOwner callbacks()
	{
		return {this,holdPage,mapPage,dropPages,stillUsable,nullptr,nullptr};
	}
};

n150_platform_status_v3 baseV3()
{
	n150_platform_status v1{};
	v1.version=1; v1.modules=0x7f; v1.phase=N150_NO_OWNER; v1.liveBoot=1;
	n150_platform_status_v2 v2{};
	v2.v1=v1; v2.version=2; v2.size=sizeof(v2);
	v2.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	v2.dmaTransition=N150_DMA_NOT_STARTED;
	v2.gpuSubmission=N150_GPU_NONE;
	v2.verification=N150_VERIFY_NOT_RUN;
	v2.outcome=N150_REPORT_NOT_RUN;
	n150_platform_status_v3 v3{};
	v3.snapshot=v2; v3.version=3; v3.size=sizeof(v3);
	return v3;
}

CachePolicyDiagnostic mapFailure()
{
	CachePolicyDiagnostic d{};
	d.validFlags=CACHE_VALID_EPOCH|CACHE_VALID_OWNER_CHECK|CACHE_VALID_BAR
		|CACHE_VALID_VM_MOCS_PAT|CACHE_VALID_VM_L3CC
		|CACHE_VALID_MAP_MOCS_PAT|CACHE_VALID_MAP_L3CC;
	d.reason=CACHE_POLICY_MAP_L3CC_FAILED;
	d.stage=CACHE_STAGE_MAP_L3CC;
	d.item=CACHE_ITEM_MAP_L3CC;
	d.nativeStatus=-17;
	d.mapMocsPatStatus=0;
	d.mapL3ccStatus=-17;
	d.ownerState=CACHE_OWNER_HELD;
	d.vmStateMocsPat=UINT32_MAX;
	d.vmStateL3cc=UINT32_MAX;
	return d;
}
}

int main()
{
	// Missing cachePolicy handoff callback blocks the production grant.
	NativeTranslatedHandoff handoff{};
	handoff.grant=grant; handoff.parked=parked; handoff.reserved=reserved;
	handoff.park=[](void*,uint64_t,ParkPurpose,const BcsReturn*) { return true; }; handoff.unpark=transition; handoff.record=record;
	handoff.failure=failure; handoff.dmaState=dmaState; handoff.cleanup=cleanup;
	assert(!handoff.complete());
	handoff.cachePolicy=cachePolicy;
	assert(!handoff.complete());
	handoff.workStatus=[](void*,uint64_t)->int32_t { return 0; };
	assert(!handoff.complete());
	handoff.enter=[](void*,uint64_t,bool) { return true; };
	assert(!handoff.complete());
	handoff.leave=handoff.enter;
	assert(!handoff.complete());
	handoff.confirm=[](void*,uint64_t,const NativeScanoutInfo&) { return true; };
	assert(!handoff.complete()); // legacy provider has no shared observation
	TransitionClock clock;
	handoff.cookie=&clock;
	assert(!handoff.complete()); // v5 is too short to convey a platform preimage
	BcsOriginal image;
	handoff.original=&image;
	assert(!handoff.complete());
	handoff.requestLegacy=[](void*,uint64_t,const LegacyEntry&) { return false; };
	assert(handoff.complete());

	// The production DmaSession factory must pass the owner epoch unchanged.
	DmaSessionOwner owner{};
	auto session=dmaSession(owner);
	assert(session.valid());
	CachePolicyDiagnostic forwarded{};
	forwarded.reason=CACHE_POLICY_MAP_L3CC_FAILED;
	forwarded.nativeStatus=-17;
	const uint64_t epoch=owner.epoch();
	session.reportCachePolicy(epoch,forwarded);
	assert(owner.lastEpoch==epoch);
	assert(owner.lastEvidence.reason==CACHE_POLICY_MAP_L3CC_FAILED);
	assert(session.cacheQuiesceFn(session.cookie));
	assert(session.cacheQuiescedFn(session.cookie));
	assert(session.cacheResumeFn(session.cookie));
	assert(!session.enter(epoch+1,false));
	assert(session.enter(epoch,true) && owner.active && owner.inRecovery);
	assert(!session.leave(epoch,false) && owner.active);
	assert(session.leave(epoch,true) && !owner.active);
	assert(session.enter(epoch,false) && !owner.inRecovery);
	assert(session.leave(epoch,false) && !owner.active);
	auto missingCallback=session;
	missingCallback.enterFn=nullptr;
	assert(!missingCallback.valid() && !missingCallback.enter(epoch,false));
	missingCallback=session; missingCallback.leaveFn=nullptr;
	assert(!missingCallback.valid() && !missingCallback.enter(epoch,true));
	missingCallback=session;
	missingCallback.cachePolicyFn=nullptr;
	assert(!missingCallback.valid());
	missingCallback=session; missingCallback.cacheQuiesceFn=nullptr;
	assert(!missingCallback.valid());
	missingCallback=session; missingCallback.cacheQuiescedFn=nullptr;
	assert(!missingCallback.valid());
	missingCallback=session; missingCallback.cacheResumeFn=nullptr;
	assert(!missingCallback.valid());

	// The actual Platform46d4 cache evidence state accepts only its exact
	// retained epoch and accumulates evidence from open through cleanup.
	CachePolicyReportState state;
	state.reset();
	const auto v3=baseV3();
	auto d=mapFailure();
	assert(validCachePolicyDiagnostic(d));
	assert(!state.record(epoch,true,epoch+1,d,B_BAD_DATA));
	assert(!state.seen());
	assert(!state.record(epoch,false,epoch,d,B_BAD_DATA));
	assert(state.record(epoch,true,epoch,d,B_BAD_DATA));
	assert(state.seen() && state.epoch()==epoch);

	n150_platform_status_v4 report{};
	state.snapshot(v3,report);
	assert(n150_valid_platform_status_v3(report.snapshot));
	assert(n150_valid_platform_status_v4(report));
	assert(report.cache.reason==CACHE_POLICY_MAP_L3CC_FAILED);
	assert(report.cache.nativeStatus==-17);

	// Cleanup is a second diagnostic channel. The primary cache reason and
	// first native status cannot be replaced by a later cleanup failure.
	auto afterCleanup=d;
	afterCleanup.validFlags|=CACHE_VALID_CLEANUP_ATTEMPTED;
	afterCleanup.cleanupStatus=-8;
	afterCleanup.cleanupFirstError=-8;
	assert(validCachePolicyDiagnostic(afterCleanup));
	assert(state.record(epoch,true,epoch,afterCleanup,B_BAD_DATA));
	state.snapshot(v3,report);
	assert(report.cache.reason==CACHE_POLICY_MAP_L3CC_FAILED);
	assert(report.cache.nativeStatus==-17);
	assert(report.cache.cleanupStatus==-8);
	assert(report.cache.cleanupFirstError==-8);

	// A proven retry can complete cleanup, but does not erase the first
	// cleanup error or the immutable primary cause.
	auto retry=afterCleanup;
	retry.cleanupStatus=0;
	retry.validFlags|=CACHE_VALID_CLEANUP_COMPLETE;
	assert(validCachePolicyDiagnostic(retry));
	assert(state.record(epoch,true,epoch,retry,B_BAD_DATA));
	state.snapshot(v3,report);
	assert(report.cache.cleanupStatus==0);
	assert(report.cache.cleanupFirstError==-8);
	assert(report.cache.reason==CACHE_POLICY_MAP_L3CC_FAILED);
	assert(report.cache.nativeStatus==-17);

	auto laterFailure=retry;
	laterFailure.reason=CACHE_POLICY_MOCS3_MISMATCH;
	laterFailure.stage=CACHE_STAGE_POLICY;
	laterFailure.item=CACHE_ITEM_MOCS3;
	laterFailure.nativeStatus=-19;
	assert(validCachePolicyDiagnostic(laterFailure));
	assert(!state.record(epoch,true,epoch,laterFailure,B_BAD_DATA));
	state.snapshot(v3,report);
	assert(report.cache.reason==CACHE_POLICY_MAP_L3CC_FAILED);
	assert(report.cache.nativeStatus==-17);

	// A malformed internal diagnostic is not surfaced as a valid V4 record;
	// V3 remains independently well-formed and readable.
	CachePolicyReportState invalidState;
	invalidState.reset();
	auto invalid=d;
	invalid.reason=CACHE_POLICY_REASON_LIMIT;
	assert(invalidState.record(epoch,true,epoch,invalid,B_BAD_DATA));
	n150_platform_status_v4 invalidReport{};
	invalidState.snapshot(v3,invalidReport);
	assert(n150_valid_platform_status_v3(invalidReport.snapshot));
	assert(!n150_valid_platform_status_v4(invalidReport));

	puts("PASS: handoff completeness, exact epoch forwarding, V4 owner state and cleanup immutability");
	return 0;
}
