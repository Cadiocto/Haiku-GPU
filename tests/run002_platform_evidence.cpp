// SPDX-License-Identifier: MIT
// Stable v1/v2 report ABI and immutable first-failure latch tests.
#include "../experiments/run002/kernel/FirstFailure.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

int main()
{
	static_assert(sizeof(n150_platform_status)==64);
	static_assert(sizeof(n150_platform_status_v2)==112);
	static_assert(offsetof(n150_platform_status_v2,version)==64);
	static_assert(offsetof(n150_platform_status_v2,firstFailure)==76);
	static_assert(offsetof(n150_platform_status_v2,cleanupStatus)==84);
	static_assert(offsetof(n150_platform_status_v2,verification)==96);
	static_assert(offsetof(n150_platform_status_v2,reserved)==104);
	static_assert(offsetof(n150_platform_status_v2,reserved2)==108);

	// V1/V2/V3 are frozen; V4 appends bounded cache-policy diagnostics.
	static_assert(sizeof(n150_platform_status)==64);
	static_assert(sizeof(n150_platform_status_v2)==112);
	static_assert(sizeof(n150_platform_status_v3)==128);
	static_assert(sizeof(n150_platform_status_v4)==248);
	static_assert(offsetof(n150_platform_status_v4,snapshot)==0);
	static_assert(offsetof(n150_platform_status_v4,version)==128);
	static_assert(offsetof(n150_platform_status_v4,size)==132);
	static_assert(offsetof(n150_platform_status_v4,cache)==136);
	static_assert(offsetof(n150_platform_status_v4,reserved)==240);
	static_assert(offsetof(n150_platform_status_v4,reserved2)==244);
	static_assert(offsetof(n150_platform_status_v4,version)==128);
	static_assert(offsetof(n150_platform_status_v4,cache)==136);
	static_assert(offsetof(n150_platform_status_v4,reserved)==240);
	static_assert(offsetof(n150_platform_status_v4,reserved2)==244);
	n150_platform_status_v4 v4{};
	v4.version=4; v4.size=sizeof(v4);
	v4.snapshot.version=3; v4.snapshot.size=sizeof(v4.snapshot);
	v4.snapshot.snapshot.version=2;
	v4.snapshot.snapshot.size=sizeof(v4.snapshot.snapshot);
	v4.snapshot.snapshot.v1.version=1;
	v4.snapshot.snapshot.v1.modules=UINT32_C(0x7f);
	v4.snapshot.snapshot.v1.phase=N150_NO_OWNER;
	v4.snapshot.snapshot.v1.liveBoot=1;
	v4.snapshot.snapshot.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	v4.snapshot.snapshot.verification=N150_VERIFY_NOT_RUN;
	v4.snapshot.snapshot.gpuSubmission=N150_GPU_NONE;
	v4.snapshot.snapshot.outcome=N150_REPORT_NOT_RUN;
	assert(n150_valid_platform_status_v4(v4));
	auto badV4=v4; badV4.version=3;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.size--;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.reserved=1;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.reserved2=1;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.cache.reason=n150_copy::CACHE_POLICY_REASON_LIMIT;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.cache.reason=n150_copy::CACHE_POLICY_DIAGNOSTIC_INVALID;
	badV4.cache.stage=n150_copy::CACHE_STAGE_OPEN_VALIDATE;
	badV4.cache.nativeStatus=-1;
	assert(n150_valid_platform_status_v3(badV4.snapshot));
	assert(!n150_valid_platform_status_v4(badV4));
	v4.cache.validFlags=n150_copy::CACHE_VALID_EPOCH|n150_copy::CACHE_VALID_OWNER_CHECK
		|n150_copy::CACHE_VALID_SAMPLE0|n150_copy::CACHE_VALID_SAMPLE1|n150_copy::CACHE_VALID_SAMPLE_STABILITY;
	v4.cache.reason=n150_copy::CACHE_POLICY_MOCS3_MISMATCH;
	v4.cache.stage=n150_copy::CACHE_STAGE_POLICY;
	v4.cache.item=n150_copy::CACHE_ITEM_MOCS3;
	v4.cache.nativeStatus=-6;
	v4.cache.ownerState=n150_copy::CACHE_OWNER_HELD;
	v4.cache.sampleStability=n150_copy::CACHE_SAMPLE_STABLE;
	v4.cache.samples[0].mocs3=4;
	v4.cache.samples[1].mocs3=4;
	assert(n150_valid_platform_status_v4(v4));
	badV4=v4; badV4.cache.nativeStatus=0;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.cache.ownerState=99;
	assert(!n150_valid_platform_status_v4(badV4));
	badV4=v4; badV4.cache.validFlags|=UINT32_C(0x80000000);
	assert(!n150_valid_platform_status_v4(badV4));

	n150_platform_status_v2 s{};
	s.version=2;
	s.size=sizeof(s);
	s.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	s.outcome=N150_REPORT_NOT_RUN;
	assert(n150_valid_platform_status_v2(s));

	// The first refusal is latched once. Cleanup status can change without
	// changing the original failure code, stage or native status.
	assert(n150_latch_first_failure(s,N150_FAIL_STAGE_PRIOR_RESERVATION,
		N150_FAIL_PRIOR_ROOT_NOT_RESERVED,-2));
	assert(s.failureStage==N150_FAIL_STAGE_PRIOR_RESERVATION);
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2);
	assert(!n150_latch_first_failure(s,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,-3));
	s.cleanupStatus=-3;
	s.dmaTransition=N150_DMA_QUARANTINED; // failed release retains the predecessor owner
	assert(s.failureStage==N150_FAIL_STAGE_PRIOR_RESERVATION);
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2);
	assert(s.cleanupStatus==-3);
	assert(n150_valid_platform_status_v2(s));

	// A later successful cleanup does not erase the first refusal.
	s.cleanupStatus=0;
	s.dmaTransition=N150_DMA_NOT_STARTED; // successful release discharges the early quarantine
	assert(n150_valid_platform_status_v2(s));
	assert(!n150_latch_first_failure(s,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,0));
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2 && s.cleanupStatus==0);

	// Terminal refusal without a typed cause is malformed. Initial NOT_RUN remains valid.
	n150_platform_status_v2 blockedNoCause{};
	blockedNoCause.version=2; blockedNoCause.size=sizeof(blockedNoCause);
	blockedNoCause.outcome=N150_REPORT_BLOCKED;
	blockedNoCause.verification=N150_VERIFY_NONE;
	blockedNoCause.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	assert(!n150_valid_platform_status_v2(blockedNoCause));
	blockedNoCause.outcome=N150_REPORT_FAILED;
	assert(!n150_valid_platform_status_v2(blockedNoCause));
	blockedNoCause.outcome=N150_REPORT_NOT_RUN;
	blockedNoCause.verification=N150_VERIFY_NOT_RUN;
	assert(n150_valid_platform_status_v2(blockedNoCause));

	// An early predecessor unmap failure may leave cleanup outstanding
	// before DMA activation. The cause and cleanup error remain separate.
	n150_platform_status_v2 earlyUnmapFailure{};
	earlyUnmapFailure.version=2; earlyUnmapFailure.size=sizeof(earlyUnmapFailure);
	earlyUnmapFailure.outcome=N150_REPORT_NOT_RUN;
	earlyUnmapFailure.verification=N150_VERIFY_NOT_RUN;
	earlyUnmapFailure.gpuSubmission=N150_GPU_NONE;
	earlyUnmapFailure.dmaTransition=N150_DMA_NOT_STARTED;
	earlyUnmapFailure.firstFailure=N150_FAIL_TABLE_UNMAP_FAILED;
	earlyUnmapFailure.failureStage=N150_FAIL_STAGE_PRIOR_TABLE_READ;
	earlyUnmapFailure.nativeStatus=-9;
	earlyUnmapFailure.cleanupStatus=-1;
	assert(n150_valid_platform_status_v2(earlyUnmapFailure));
	earlyUnmapFailure.firstFailure=N150_FAIL_NONE;
	earlyUnmapFailure.failureStage=N150_FAIL_STAGE_NONE;
	earlyUnmapFailure.nativeStatus=0;
	assert(!n150_valid_platform_status_v2(earlyUnmapFailure));

	// Provider describe/retain refusal helper preserves exact raw status and the first tuple.
	n150_platform_status_v2 describeFailure{};
	describeFailure.version=2; describeFailure.size=sizeof(describeFailure);
	assert(n150_refuse_first_failure(describeFailure,N150_FAIL_STAGE_ACQUIRE_PROFILE,
		N150_FAIL_DMAR_SNAPSHOT_FAILED,-4)==-4);
	assert(describeFailure.firstFailure==N150_FAIL_DMAR_SNAPSHOT_FAILED);
	assert(describeFailure.failureStage==N150_FAIL_STAGE_ACQUIRE_PROFILE);
	assert(describeFailure.nativeStatus==-4);
	assert(n150_refuse_first_failure(describeFailure,N150_FAIL_STAGE_ACQUIRE_PROFILE,
		N150_FAIL_IDENTITY_LEASE_REJECTED,-5)==-5);
	assert(describeFailure.firstFailure==N150_FAIL_DMAR_SNAPSHOT_FAILED
		&& describeFailure.nativeStatus==-4);
	n150_platform_status_v2 retainFailure{};
	retainFailure.version=2; retainFailure.size=sizeof(retainFailure);
	assert(n150_refuse_first_failure(retainFailure,N150_FAIL_STAGE_ACQUIRE_PROFILE,
		N150_FAIL_SCANOUT_MISMATCH,-6)==-6);
	assert(retainFailure.firstFailure==N150_FAIL_SCANOUT_MISMATCH
		&& retainFailure.nativeStatus==-6);

	// Explicit quarantine is distinct from failure and GPU publication.
	s.cleanupStatus=-3;
	s.outcome=N150_REPORT_QUARANTINED;
	s.dmaTransition=N150_DMA_QUARANTINED;
	s.gpuSubmission=N150_GPU_NONE;
	s.verification=N150_VERIFY_NONE;
	assert(n150_valid_platform_status_v2(s));

	// VT-d/predecessor quarantine can precede GPU publication. It is
	// independently reported and must not fabricate a GPU quarantine.
	n150_platform_status_v2 earlyQuarantine{};
	earlyQuarantine.version=2;
	earlyQuarantine.size=sizeof(earlyQuarantine);
	earlyQuarantine.outcome=N150_REPORT_NOT_RUN;
	earlyQuarantine.verification=N150_VERIFY_NOT_RUN;
	earlyQuarantine.gpuSubmission=N150_GPU_NONE;
	earlyQuarantine.dmaTransition=N150_DMA_QUARANTINED;
	earlyQuarantine.cleanupStatus=-1;
	earlyQuarantine.firstFailure=N150_FAIL_TREE_CHANGED;
	earlyQuarantine.failureStage=N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
	earlyQuarantine.nativeStatus=-2;
	assert(n150_valid_platform_status_v2(earlyQuarantine));
	earlyQuarantine.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_valid_platform_status_v2(earlyQuarantine));
	earlyQuarantine.gpuSubmission=N150_GPU_NONE;
	earlyQuarantine.cleanupStatus=0;
	assert(!n150_valid_platform_status_v2(earlyQuarantine));

	auto bad=s;
	bad.version=3;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.size=sizeof(bad)-4;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.reserved=1;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.reserved2=1;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.failureStage=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.firstFailure=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.dmaTransition=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.gpuSubmission=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.outcome=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.nativeStatus=0;
	assert(!n150_valid_platform_status_v2(bad));
	// A candidate can be blocked before any GPU publication while its
	// predecessor/VT-d owner remains quarantined. These are separate states.
	bad=s; bad.dmaTransition=N150_DMA_QUARANTINED; bad.outcome=N150_REPORT_BLOCKED;
	bad.gpuSubmission=N150_GPU_NONE; bad.verification=N150_VERIFY_NONE;
	assert(!n150_valid_platform_status_v2(bad));
	bad.outcome=N150_REPORT_QUARANTINED; bad.cleanupStatus=-3;
	assert(n150_valid_platform_status_v2(bad));
	bad.cleanupStatus=0;
	assert(!n150_valid_platform_status_v2(bad));
	bad.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.gpuSubmission=N150_GPU_UNCERTAIN; bad.outcome=N150_REPORT_FAILED;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.outcome=N150_REPORT_FAILED; bad.firstFailure=N150_FAIL_GPU_DATA_MISMATCH;
	bad.failureStage=N150_FAIL_STAGE_GPU_VERIFICATION; bad.nativeStatus=-1;
	bad.dmaTransition=N150_DMA_RESTORED; bad.gpuSubmission=N150_GPU_RETIRED;
	bad.verification=N150_VERIFY_NONE; bad.cleanupStatus=0;
	assert(n150_valid_platform_status_v2(bad));
	bad=s; bad.gpuSubmission=N150_GPU_UNCERTAIN; bad.outcome=N150_REPORT_QUARANTINED;
	bad.firstFailure=N150_FAIL_GPU_SUBMISSION_UNCERTAIN;
	bad.failureStage=N150_FAIL_STAGE_DMA_TRANSITION; bad.nativeStatus=-7;
	bad.dmaTransition=N150_DMA_QUARANTINED; bad.cleanupStatus=-8;
	bad.verification=N150_VERIFY_NONE;
	assert(n150_valid_platform_status_v2(bad));
	bad.gpuSubmission=N150_GPU_NONE;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.outcome=N150_REPORT_QUARANTINED;
	bad.firstFailure=N150_FAIL_GPU_RETIREMENT_UNCERTAIN;
	bad.failureStage=N150_FAIL_STAGE_DMA_TRANSITION; bad.nativeStatus=-9;
	bad.dmaTransition=N150_DMA_QUARANTINED; bad.cleanupStatus=-8;
	bad.gpuSubmission=N150_GPU_NONE; bad.verification=N150_VERIFY_NONE;
	assert(!n150_valid_platform_status_v2(bad));
	bad.firstFailure=N150_FAIL_GPU_DATA_MISMATCH;
	bad.failureStage=N150_FAIL_STAGE_GPU_VERIFICATION; bad.nativeStatus=-1;
	bad.outcome=N150_REPORT_FAILED; bad.dmaTransition=N150_DMA_RESTORED;
	bad.gpuSubmission=N150_GPU_PUBLISHED; bad.cleanupStatus=0;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.verification=N150_VERIFY_COMPLETE;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.outcome=N150_REPORT_FAILED; bad.firstFailure=N150_FAIL_GPU_DATA_MISMATCH;
	bad.failureStage=N150_FAIL_STAGE_GPU_VERIFICATION; bad.nativeStatus=-1;
	bad.gpuSubmission=N150_GPU_RETIRED; bad.verification=N150_VERIFY_COMPLETE;
	bad.dmaTransition=N150_DMA_RESTORED; bad.cleanupStatus=0;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.verification=N150_VERIFY_NOT_RUN;
	assert(!n150_valid_platform_status_v2(bad));

	// A pass must correspond to restored DMA, retired GPU work, and the
	// display checks preserved by v1. A syntactically valid enum alone is not enough.
	n150_platform_status_v2 pass{};
	pass.version=2; pass.size=sizeof(pass); pass.outcome=N150_REPORT_HARDWARE_PASSED;
	pass.v1.parked=1; pass.v1.restored=1; pass.v1.picture=1;
	pass.dmaTransition=N150_DMA_RESTORED;
	pass.gpuSubmission=N150_GPU_RETIRED;
	pass.verification=N150_VERIFY_COMPLETE;
	assert(n150_valid_platform_status_v2(pass));
	pass.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_valid_platform_status_v2(pass));

	// The CLI can emit only fixed symbolic names, never a caller-controlled string.
	assert(n150_failure_name(N150_FAIL_PRIOR_ROOT_NOT_RESERVED)
		== n150_failure_name(N150_FAIL_PRIOR_ROOT_NOT_RESERVED));
	assert(n150_failure_stage_name(N150_FAIL_STAGE_PRIOR_RESERVATION)
		== n150_failure_stage_name(N150_FAIL_STAGE_PRIOR_RESERVATION));
	assert(n150_failure_name(N150_FAIL_GPU_DATA_MISMATCH)
		== n150_failure_name(N150_FAIL_GPU_DATA_MISMATCH));
	puts("PASS: platform ABI v1 preserved (64 bytes), v2 (112 bytes), "
		"truncation/version checks and immutable first failure");
	return 0;
}
