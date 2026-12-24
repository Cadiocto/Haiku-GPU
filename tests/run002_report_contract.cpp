// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/CandidateReportState.h"
#include "../experiments/run002/kernel/FirstFailure.h"
#include <assert.h>
#include <stdio.h>

static n150_platform_status makeV1()
{
	n150_platform_status p{};
	p.version=1; p.modules=UINT32_C(0x7f); p.phase=N150_NO_OWNER; p.liveBoot=1;
	return p;
}
static n150_platform_status_v2 makeV2(const n150_platform_status& p)
{
	n150_platform_status_v2 v{};
	v.v1=p; v.version=2; v.size=sizeof(v);
	v.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	v.dmaTransition=N150_DMA_NOT_STARTED;
	v.gpuSubmission=N150_GPU_NONE;
	v.verification=N150_VERIFY_NOT_RUN;
	v.outcome=N150_REPORT_NOT_RUN;
	return v;
}
static n150_candidate_result makeNotRun()
{
	n150_candidate_result r{};
	r.version=RENKU_N150_BOOT_RESULT_VERSION; r.size=sizeof(r);
	r.outcome=N150_NOT_RUN;
	return r;
}

int main()
{
	const auto platform=makeV1();
	const auto notRun=makeNotRun();
	const auto details=makeV2(platform);
	assert(n150_valid_platform_status_v1(platform));
	assert(n150_valid_platform_status_v2(details));
	assert(n150_valid_clean_usb_not_run_report(notRun,platform,details));
	auto active=platform; active.phase=N150_ACTIVE;
	assert(!n150_valid_clean_usb_not_run_report(notRun,active,makeV2(active)));
	auto engines=platform; engines.engines=1;
	assert(!n150_valid_clean_usb_not_run_report(notRun,engines,makeV2(engines)));

	// Partial module inventory and non-Live boot are structurally valid v1
	// diagnostics, but they are not an acceptable USB negative control.
	auto partial=platform; partial.modules=UINT32_C(0x3f); partial.liveBoot=0;
	auto partialV2=makeV2(partial);
	assert(n150_valid_platform_status_v1(partial));
	assert(n150_valid_platform_status_v2(partialV2));
	assert(n150_validate_candidate_report(true,notRun,true,partial,true,partialV2));
	assert(!n150_valid_clean_usb_not_run_report(notRun,partial,partialV2));
	partial=platform; partial.modules=UINT32_C(0x80);
	assert(!n150_valid_platform_status_v1(partial));

	// Missing v1, v2 or the boot-result structure is never NOT_RUN success.
	assert(!n150_validate_candidate_report(true,notRun,false,platform,true,details));
	assert(!n150_validate_candidate_report(true,notRun,true,platform,false,details));
	assert(!n150_validate_candidate_report(false,notRun,true,platform,true,details));

	// Malformed v2 must fail exact version, size and reserved-field checks.
	auto bad=details; bad.version=3;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.size--;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.reserved=1;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.reserved2=1;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));

	// The v1 ioctl and the v1 prefix embedded in v2 must be byte-consistent.
	bad=details; bad.v1.modules=UINT32_C(0x3f);
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	auto badV1=platform; badV1.liveBoot=0;
	auto badV1Details=makeV2(badV1);
	assert(n150_validate_candidate_report(true,notRun,true,badV1,true,badV1Details));
	assert(!n150_valid_clean_usb_not_run_report(notRun,badV1,badV1Details));
	badV1=platform; badV1.version=2;
	assert(!n150_validate_candidate_report(true,notRun,true,badV1,true,details));

	// Candidate outcome, verification and GPU publication must agree with v2.
	bad=details; bad.outcome=N150_REPORT_FAILED;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.verification=N150_VERIFY_NONE;
	assert(!n150_validate_candidate_report(true,notRun,true,platform,true,bad));
	bad=details; bad.dmaTransition=N150_DMA_QUARANTINED;
	bad.firstFailure=N150_FAIL_TREE_CHANGED;
	bad.failureStage=N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
	bad.nativeStatus=-7; bad.cleanupStatus=-8;
	bad.outcome=N150_REPORT_QUARANTINED;
	assert(!n150_valid_clean_usb_not_run_report(notRun,platform,bad));

	// A zero-mask NOT_RUN record cannot hide nonzero auxiliary status fields.
	auto forged=notRun; forged.copyResult=1;
	assert(!n150_valid_outcome(forged));
	forged=notRun; forged.elapsedUs=1;
	assert(!n150_valid_outcome(forged));
	forged=notRun; forged.submitted=N150_EXEC_BOTH;
	assert(!n150_valid_outcome(forged));

	// Prior-tree failure, successful cleanup. First cause is immutable.
	auto priorClean=makeV2(platform);
	assert(n150_latch_first_failure(priorClean,N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
		N150_FAIL_TREE_CHANGED,-7));
	priorClean.cleanupStatus=0;
	n150_candidate_result blocked{};
	blocked.version=RENKU_N150_BOOT_RESULT_VERSION; blocked.size=sizeof(blocked);
	blocked.startup=-7; blocked.outcome=N150_BLOCKED; blocked.elapsedUs=100;
	assert(n150_merge_candidate_report(priorClean,blocked));
	assert(priorClean.firstFailure==N150_FAIL_TREE_CHANGED);
	assert(priorClean.outcome==N150_REPORT_BLOCKED);
	assert(priorClean.failureStage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK);
	assert(priorClean.nativeStatus==-7 && priorClean.cleanupStatus==0);
	assert(priorClean.gpuSubmission==N150_GPU_NONE);
	assert(priorClean.verification==N150_VERIFY_NONE);
	assert(blocked.submitted==0 && blocked.verified==0);
	assert(n150_candidate_result_matches_platform_v2(blocked,priorClean));

	// Prior-tree failure followed by cleanup failure. The later failure may
	// update cleanupStatus/quarantine but cannot replace the original cause.
	auto priorQuarantine=makeV2(platform);
	assert(n150_latch_first_failure(priorQuarantine,N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
		N150_FAIL_TREE_CHANGED,-7));
	assert(!n150_latch_first_failure(priorQuarantine,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,-8));
	priorQuarantine.cleanupStatus=-8;
	n150_candidate_result quarantine{};
	quarantine.version=RENKU_N150_BOOT_RESULT_VERSION; quarantine.size=sizeof(quarantine);
	quarantine.startup=-7; quarantine.teardown=-8;
	quarantine.outcome=N150_QUARANTINED;
	assert(n150_merge_candidate_report(priorQuarantine,quarantine));
	assert(priorQuarantine.firstFailure==N150_FAIL_TREE_CHANGED);
	assert(priorQuarantine.failureStage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK);
	assert(priorQuarantine.nativeStatus==-7 && priorQuarantine.cleanupStatus==-8);
	assert(priorQuarantine.dmaTransition==N150_DMA_NOT_STARTED);
	assert(priorQuarantine.outcome==N150_REPORT_QUARANTINED);
	assert(priorQuarantine.gpuSubmission==N150_GPU_NONE);
	assert(priorQuarantine.verification==N150_VERIFY_NONE);
	assert(quarantine.submitted==0 && quarantine.verified==0);
	assert(quarantine.teardown!=0);
	assert(n150_candidate_result_matches_platform_v2(quarantine,priorQuarantine));

	// V4 cache refusal must agree with the V2/V3 immutable first failure.
	auto cacheDetails=makeV2(platform);
	assert(n150_latch_first_failure(cacheDetails,N150_FAIL_STAGE_ACQUIRE_POLICY,
		N150_FAIL_MEMORY_POLICY_REJECTED,-17));
	cacheDetails.cleanupStatus=0;
	n150_candidate_result cacheBlocked{};
	cacheBlocked.version=RENKU_N150_BOOT_RESULT_VERSION;
	cacheBlocked.size=sizeof(cacheBlocked);
	cacheBlocked.startup=-17;
	cacheBlocked.outcome=N150_BLOCKED;
	cacheBlocked.elapsedUs=19;
	assert(n150_merge_candidate_report(cacheDetails,cacheBlocked,true));

	n150_platform_status_v3 cacheV3{};
	cacheV3.snapshot=cacheDetails;
	cacheV3.version=3; cacheV3.size=sizeof(cacheV3);
	cacheV3.cleanupReported=1;
	n150_platform_status_v4 extended{};
	extended.snapshot=cacheV3;
	extended.version=4; extended.size=sizeof(extended);
	auto& cache=extended.cache;
	cache.validFlags=n150_copy::CACHE_VALID_EPOCH|n150_copy::CACHE_VALID_OWNER_CHECK
		|n150_copy::CACHE_VALID_BAR|n150_copy::CACHE_VALID_VM_MOCS_PAT
		|n150_copy::CACHE_VALID_VM_L3CC|n150_copy::CACHE_VALID_MAP_MOCS_PAT
		|n150_copy::CACHE_VALID_MAP_L3CC|n150_copy::CACHE_VALID_CLEANUP_ATTEMPTED
		|n150_copy::CACHE_VALID_CLEANUP_COMPLETE;
	cache.reason=n150_copy::CACHE_POLICY_MAP_L3CC_FAILED;
	cache.stage=n150_copy::CACHE_STAGE_MAP_L3CC;
	cache.item=n150_copy::CACHE_ITEM_MAP_L3CC;
	cache.nativeStatus=-17;
	cache.mapMocsPatStatus=0;
	cache.mapL3ccStatus=-17;
	cache.cleanupStatus=0;
	cache.ownerState=n150_copy::CACHE_OWNER_HELD;
	cache.vmStateMocsPat=UINT32_MAX;
	cache.vmStateL3cc=UINT32_MAX;
	assert(n150_valid_platform_status_v3(cacheV3));
	assert(n150_valid_platform_status_v4(extended));
	assert(n150_validate_candidate_report_v4(cacheBlocked,platform,extended));

	auto badV4=extended; badV4.version=3;
	assert(!n150_validate_candidate_report_v4(cacheBlocked,platform,badV4));
	badV4=extended; badV4.cache.reason=n150_copy::CACHE_POLICY_REASON_LIMIT;
	assert(!n150_validate_candidate_report_v4(cacheBlocked,platform,badV4));
	badV4=extended; badV4.cache.nativeStatus=-18;
	assert(!n150_validate_candidate_report_v4(cacheBlocked,platform,badV4));
	badV4=extended; badV4.snapshot.snapshot.firstFailure=N150_FAIL_ROUTE_LEASE_LOST;
	badV4.snapshot.snapshot.failureStage=N150_FAIL_STAGE_ACQUIRE_PROFILE;
	badV4.snapshot.snapshot.nativeStatus=-19;
	assert(n150_valid_platform_status_v4(badV4));
	assert(!n150_validate_candidate_report_v4(cacheBlocked,platform,badV4));
	badV4=extended; badV4.snapshot.snapshot.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_validate_candidate_report_v4(cacheBlocked,platform,badV4));

	puts("PASS: strict V1/V2/V3/V4 report ABI and immutable first failure");
	return 0;
}
