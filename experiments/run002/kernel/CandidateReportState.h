// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_REPORT_STATE_H
#define RENKU_RUN002_CANDIDATE_REPORT_STATE_H
#include "PlatformEvidence.h"
#include "CandidateBootResult.h"

inline uint32_t n150_candidate_platform_outcome(uint32_t outcome)
{
	switch (outcome) {
		case N150_NOT_RUN: return N150_REPORT_NOT_RUN;
		case N150_RUNNING: return N150_REPORT_RUNNING;
		case N150_BLOCKED: return N150_REPORT_BLOCKED;
		case N150_FAILED: return N150_REPORT_FAILED;
		case N150_QUARANTINED: return N150_REPORT_QUARANTINED;
		case N150_HARDWARE_PASSED: return N150_REPORT_HARDWARE_PASSED;
		default: return UINT32_MAX;
	}
}

inline uint32_t n150_candidate_verification(const n150_candidate_result& r)
{
	return r.outcome==N150_NOT_RUN ? N150_VERIFY_NOT_RUN
		: r.verified==N150_EXEC_BOTH ? N150_VERIFY_COMPLETE
		: r.verified ? N150_VERIFY_PARTIAL : N150_VERIFY_NONE;
}

inline uint32_t n150_candidate_gpu_submission(const n150_candidate_result& r)
{
	const bool uncertain=r.copy==N150_EXEC_JOB_PUBLICATION_UNCERTAIN
		|| r.fill==N150_EXEC_JOB_PUBLICATION_UNCERTAIN;
	const bool retired=r.submitted==N150_EXEC_BOTH
		&& (r.copy==N150_EXEC_JOB_VERIFIED || r.copy==N150_EXEC_JOB_MISMATCH
			|| r.copy==N150_EXEC_JOB_CLEANUP_PENDING)
		&& (r.fill==N150_EXEC_JOB_VERIFIED || r.fill==N150_EXEC_JOB_MISMATCH
			|| r.fill==N150_EXEC_JOB_CLEANUP_PENDING);
	if (uncertain) return N150_GPU_UNCERTAIN;
	if (retired) return N150_GPU_RETIRED;
	if (r.submitted) return N150_GPU_PUBLISHED;
	return N150_GPU_NONE;
}

inline bool n150_candidate_result_matches_platform_v2(
	const n150_candidate_result& result,const n150_platform_status_v2& details,
	bool cleanupReported)
{
	if (!n150_valid_outcome(result) || !n150_valid_platform_status_v1(details.v1)
		|| !n150_valid_platform_status_v2(details,cleanupReported))
		return false;
	if (details.outcome!=n150_candidate_platform_outcome(result.outcome)
		|| details.verification!=n150_candidate_verification(result)
		|| details.gpuSubmission!=n150_candidate_gpu_submission(result))
		return false;

	if (result.teardown==0) {
		if (cleanupReported && details.cleanupStatus!=0)
			return false;
	} else if (!cleanupReported || details.cleanupStatus==0) {
		return false;
	}

	// A clean NOT_RUN is the foreign-GPU negative control: no failure,
	// cleanup error, DMA transition, publication, verification or quarantine.
	if (result.outcome==N150_NOT_RUN) {
		if (result.startup || result.teardown || result.copy || result.fill
			|| result.copyResult || result.fillResult || result.submitted
			|| result.verified || result.elapsedUs
			|| details.firstFailure!=N150_FAIL_NONE
			|| details.failureStage!=N150_FAIL_STAGE_NONE || details.nativeStatus!=0
			|| (cleanupReported && details.cleanupStatus!=0)
			|| details.dmaTransition!=N150_DMA_NOT_STARTED
			|| details.gpuSubmission!=N150_GPU_NONE
			|| details.verification!=N150_VERIFY_NOT_RUN
			|| details.outcome!=N150_REPORT_NOT_RUN)
			return false;
	}
	return true;
}

inline bool n150_candidate_result_matches_platform_v2(
	const n150_candidate_result& result,const n150_platform_status_v2& details)
{
	return n150_candidate_result_matches_platform_v2(result,details,
		details.cleanupStatus!=N150_NATIVE_STATUS_UNSET);
}

inline bool n150_validate_candidate_report_v3(const n150_candidate_result& result,
	const n150_platform_status& v1,const n150_platform_status_v3& x)
{
	return n150_valid_platform_status_v3(x)
		&& n150_same_platform_status_v1(v1,x.snapshot.v1)
		&& n150_candidate_result_matches_platform_v2(result,x.snapshot,x.cleanupReported!=0);
}
inline bool n150_validate_candidate_report_v4(const n150_candidate_result& result,
	const n150_platform_status& v1,const n150_platform_status_v4& x)
{
	if (!n150_valid_platform_status_v4(x)
		|| !n150_same_platform_status_v1(v1,x.snapshot.snapshot.v1)
		|| !n150_candidate_result_matches_platform_v2(result,x.snapshot.snapshot,
			x.snapshot.cleanupReported!=0))
		return false;
	const auto& cache=x.cache;
	const auto& report=x.snapshot.snapshot;
	// Quiesce can fail inside the platform before the policy wrapper.
	// Only the matching pre-submit stage, reason and status are admissible.
	if (cache.reason!=n150_copy::CACHE_POLICY_NONE
		&& !(cache.validFlags&n150_copy::CACHE_VALID_OPEN_COMPLETE)) {
		if (cache.reason==n150_copy::CACHE_POLICY_QUIESCE_FAILED
			&& report.failureStage!=N150_FAIL_STAGE_ACQUIRE_POLICY) {
			const bool scan=report.firstFailure==N150_FAIL_SCANOUT_REVALIDATION
				&& report.v1.picture==2 && (report.failureStage==N150_FAIL_STAGE_DMA_TRANSITION
					|| report.failureStage==N150_FAIL_STAGE_DMA_RESTORE);
			const bool park=report.failureStage==N150_FAIL_STAGE_DMA_TRANSITION
				&& (report.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED
					|| report.firstFailure==N150_FAIL_ROUTE_LEASE_LOST);
			return (scan || park) && report.nativeStatus==cache.nativeStatus
				&& cache.stage==n150_copy::CACHE_STAGE_POLICY
				&& cache.item==n150_copy::CACHE_ITEM_OWNER
				&& (cache.validFlags&n150_copy::CACHE_VALID_VIEW_MOCS_PAT)
				&& (cache.validFlags&n150_copy::CACHE_VALID_VIEW_L3CC)
				&& !(cache.validFlags&n150_copy::CACHE_VALID_TABLES_READY)
				&& report.dmaTransition==N150_DMA_NOT_STARTED && report.gpuSubmission==N150_GPU_NONE
				&& report.verification==N150_VERIFY_NONE && result.startup!=0
				&& x.snapshot.cleanupReported && (result.teardown!=0
					|| (result.startup==report.nativeStatus && cache.cleanupStatus==0
						&& (cache.validFlags&n150_copy::CACHE_VALID_CLEANUP_COMPLETE)
						&& cache.cleanupFirstError==n150_copy::CACHE_POLICY_STATUS_UNSET));
		}
		if (report.firstFailure!=N150_FAIL_MEMORY_POLICY_REJECTED
			|| report.failureStage!=N150_FAIL_STAGE_ACQUIRE_POLICY)
			return false;
		// If cleanup succeeded, preserve the exact NativeCachePolicy status.
		// A failed cleanup may cause the outer API to return B_BUSY while the
		// cache record correctly preserves the earlier primary native status.
		if (cache.cleanupFirstError==n150_copy::CACHE_POLICY_STATUS_UNSET
			&& cache.cleanupStatus==0 && report.nativeStatus!=cache.nativeStatus)
			return false;
	}
	return true;
}

inline bool n150_validate_candidate_report(bool haveResult,
	const n150_candidate_result& result,bool haveV1,
	const n150_platform_status& v1,bool haveV2,
	const n150_platform_status_v2& v2)
{
	if (!haveResult || !haveV1 || !haveV2
		|| !n150_valid_outcome(result) || !n150_valid_platform_status_v1(v1)
		|| !n150_valid_platform_status_v2(v2)
		|| !n150_same_platform_status_v1(v1,v2.v1))
		return false;
	return n150_candidate_result_matches_platform_v2(result,v2);
}

inline bool n150_valid_clean_usb_not_run_report(
	const n150_candidate_result& result,const n150_platform_status& v1,
	const n150_platform_status_v2& v2)
{
	return n150_validate_candidate_report(true,result,true,v1,true,v2)
		&& v1.modules==UINT32_C(0x7f) && v1.liveBoot==1
		&& v1.phase==N150_NO_OWNER && !v1.engines && !v1.failedEngine
		&& !v1.parked && !v1.restored && !v1.picture
		&& !v1.cap && !v1.ecap && !v1.formatKnown && !v1.priorAw && !v1.selectedAw
		&& result.outcome==N150_NOT_RUN && result.startup==0 && result.teardown==0
		&& result.submitted==0 && result.verified==0
		&& v2.firstFailure==N150_FAIL_NONE
		&& v2.failureStage==N150_FAIL_STAGE_NONE && v2.nativeStatus==0
		&& (v2.cleanupStatus==N150_NATIVE_STATUS_UNSET || v2.cleanupStatus==0)
		&& v2.dmaTransition==N150_DMA_NOT_STARTED
		&& v2.gpuSubmission==N150_GPU_NONE
		&& v2.verification==N150_VERIFY_NOT_RUN
		&& v2.outcome==N150_REPORT_NOT_RUN;
}

inline bool n150_merge_candidate_report(n150_platform_status_v2& details,
	const n150_candidate_result& result,bool cleanupReported)
{
	if (!n150_valid_outcome(result)) return false;
	const uint32_t outcome=n150_candidate_platform_outcome(result.outcome);
	if (outcome==UINT32_MAX) return false;
	details.outcome=outcome;
	details.verification=n150_candidate_verification(result);
	details.gpuSubmission=n150_candidate_gpu_submission(result);
	return n150_candidate_result_matches_platform_v2(result,details,cleanupReported);
}
inline bool n150_merge_candidate_report(n150_platform_status_v2& details,
	const n150_candidate_result& result)
{
	return n150_merge_candidate_report(details,result,
		details.cleanupStatus!=N150_NATIVE_STATUS_UNSET);
}
#endif
