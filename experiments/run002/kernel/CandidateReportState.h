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

	// CandidateBootExercise dispatches one paired job. Partial verification
	// can mean one mismatched rectangle, never half a publication.
	if (result.submitted && (result.submitted!=N150_EXEC_BOTH
		|| details.dmaTransition==N150_DMA_NOT_STARTED)) return false;
	if (details.gpuSubmission==N150_GPU_PUBLISHED
		&& (result.copy!=N150_EXEC_JOB_QUARANTINE || result.fill!=N150_EXEC_JOB_QUARANTINE))
		return false;
	const bool mismatch=result.copy==N150_EXEC_JOB_MISMATCH
		|| result.fill==N150_EXEC_JOB_MISMATCH;
	const unsigned passed=(result.copy==N150_EXEC_JOB_VERIFIED ? N150_EXEC_COPY : 0)
		| (result.fill==N150_EXEC_JOB_VERIFIED ? N150_EXEC_FILL : 0);
	if (!passed && !mismatch && result.copy!=result.fill) return false;
	if (details.firstFailure==N150_FAIL_GPU_DATA_MISMATCH
		&& (!mismatch || details.failureStage!=N150_FAIL_STAGE_GPU_VERIFICATION)) return false;
	if (passed || mismatch) {
		if (result.startup || details.gpuSubmission!=N150_GPU_RETIRED
			|| (result.copy!=N150_EXEC_JOB_VERIFIED && result.copy!=N150_EXEC_JOB_MISMATCH)
			|| (result.fill!=N150_EXEC_JOB_VERIFIED && result.fill!=N150_EXEC_JOB_MISMATCH))
			return false;
		// The panel check can invalidate the pair after both data checks
		// succeeded. It cannot erase just one bit or repair a mismatch.
		const bool panelFailure=passed==N150_EXEC_BOTH && !result.verified
			&& result.outcome==N150_FAILED && details.firstFailure!=N150_FAIL_NONE;
		if (result.verified!=passed && !panelFailure) return false;
	}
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
// matchPrior() rereads an existing set of pages. It never decodes a new
// tree or admits additional tables after the first capture.
inline bool n150_prior_recheck_failure(uint32_t code)
{
	switch (code) {
		case N150_FAIL_ROUTE_LEASE_LOST:
		case N150_FAIL_EFI_MISSING:
		case N150_FAIL_EFI_INVALID:
		case N150_FAIL_PRIOR_ROOT_OVERLAP:
		case N150_FAIL_PRIOR_ROOT_IN_APERTURE:
		case N150_FAIL_TABLE_ADDRESS_INVALID:
		case N150_FAIL_TABLE_NOT_IN_INVENTORY:
		case N150_FAIL_TABLE_NOT_RESERVED:
		case N150_FAIL_TABLE_MAP_FAILED:
		case N150_FAIL_TABLE_MAP_NULL:
		case N150_FAIL_TABLE_ROUTE_LOST:
		case N150_FAIL_TABLE_UNMAP_FAILED:
		case N150_FAIL_PREDECESSOR_READ_FAILED:
		case N150_FAIL_TREE_CHANGED:
		case N150_FAIL_PREDECESSOR_INVALID:
			return true;
		default:
			return false;
	}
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
	using namespace n150_copy;
	const bool opened=(cache.validFlags&CACHE_VALID_OPEN_COMPLETE)!=0;
	const bool clean=(cache.validFlags&CACHE_VALID_CLEANUP_COMPLETE)!=0;
	const bool terminal=result.outcome!=N150_NOT_RUN && result.outcome!=N150_RUNNING;

	// An old empty V4 cache record says nothing about quiesce. In a current
	// record, open() publishes both views *before* quiesce. Every subsequent
	// return either publishes OPEN_COMPLETE or latches a reason before close.
	// Keep the intermediate callback valid while the exercise is RUNNING.
	if (terminal && !opened && cache.reason==CACHE_POLICY_NONE
		&& (cache.validFlags&CACHE_VALID_VIEW_L3CC)) return false;
	if (result.outcome==N150_NOT_RUN && (cache.validFlags || cache.reason)) return false;
	if (terminal && (cache.validFlags&CACHE_VALID_CLEANUP_ATTEMPTED)
		&& !clean && !result.teardown) return false;
	// Current exercise records initialize both results to BadInput. An
	// uncertain publication returned before poll() could examine any data.
	// Older incomplete records do not supply this policy context.
	if (opened && report.gpuSubmission==N150_GPU_UNCERTAIN
		&& (result.startup || result.copyResult!=1 || result.fillResult!=1)) return false;
	if (result.outcome==N150_HARDWARE_PASSED
		&& (v1.phase!=N150_COMPLETE || !opened || !clean || cache.reason!=CACHE_POLICY_NONE
			|| cache.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET)) return false;

	// OPEN_COMPLETE survives a failed later live() sample. A reason-free
	// completed policy, however, must still show the exact Gen12 readbacks.
	if (terminal && opened && cache.reason==CACHE_POLICY_NONE) {
		if (cache.ownerState!=CACHE_OWNER_HELD) return false;
		for (const auto& sample : cache.samples) {
			if (sample.mocs3!=0x05 || sample.l3Pair!=UINT32_C(0x00100030)
				|| sample.pat[0]!=3 || sample.pat[1]!=1
				|| sample.pat[2]!=2 || sample.pat[3]!=0) return false;
		}
	}
	if (cache.reason!=CACHE_POLICY_NONE && !opened) {
		if (v1.phase==N150_COMPLETE || report.dmaTransition!=N150_DMA_NOT_STARTED
			|| report.gpuSubmission!=N150_GPU_NONE || report.verification!=N150_VERIFY_NONE
			|| !result.startup) return false;
		// The primary status was latched before cleanup. A failed cleanup
		// can change the outer startup value to B_BUSY, not the first cause.
		if (!result.teardown && result.startup!=report.nativeStatus) return false;
		if (cache.reason==CACHE_POLICY_QUIESCE_FAILED
			&& report.failureStage!=N150_FAIL_STAGE_ACQUIRE_POLICY) {
			if (report.nativeStatus!=cache.nativeStatus || !x.snapshot.cleanupReported)
				return false;
			// A changed predecessor or failed engine resume during open()
			// prevents release, even before a DMA transition has started.
			if (report.failureStage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK)
				return result.outcome==N150_QUARANTINED
					&& n150_prior_recheck_failure(report.firstFailure);
			if (report.failureStage==N150_FAIL_STAGE_CLEANUP)
				return result.outcome==N150_QUARANTINED && !clean
					&& ((report.firstFailure==N150_FAIL_CLEANUP_FAILED
							&& report.cleanupStatus==report.nativeStatus)
						|| report.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED
						|| report.firstFailure==N150_FAIL_SCANOUT_REVALIDATION);
			const bool scan=report.firstFailure==N150_FAIL_SCANOUT_REVALIDATION
				&& report.v1.picture==2 && (report.failureStage==N150_FAIL_STAGE_DMA_TRANSITION
					|| report.failureStage==N150_FAIL_STAGE_DMA_RESTORE);
			const bool park=report.failureStage==N150_FAIL_STAGE_DMA_TRANSITION
				&& (report.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED
					|| report.firstFailure==N150_FAIL_ROUTE_LEASE_LOST);
			return (scan || park) && (result.teardown!=0
					|| (clean && cache.cleanupFirstError==CACHE_POLICY_STATUS_UNSET));
		}
		if (report.firstFailure!=N150_FAIL_MEMORY_POLICY_REJECTED
			|| report.failureStage!=N150_FAIL_STAGE_ACQUIRE_POLICY
			|| report.nativeStatus!=cache.nativeStatus) return false;
	}
	return true;
}

#ifdef RENKU_N150_READ_SCANOUT
// This optional record adds a cause. It must not replace the first failure
// or reconstruct an absent cause from V1's changed_or_unreadable value.
inline bool n150_valid_scanout_detail(const n150_scanout_detail& detail,
	const n150_candidate_result& result,const n150_platform_status_v4& x)
{
	const auto& report=x.snapshot.snapshot;
	if (detail.version!=1 || detail.size!=sizeof(detail) || detail.reserved
		|| detail.cause>6) return false;
	if (detail.cause==0) return report.v1.picture!=2
		&& !(report.firstFailure==N150_FAIL_SCANOUT_REVALIDATION
			&& report.failureStage==N150_FAIL_STAGE_ACQUIRE_PROFILE);
	if (!report.firstFailure || result.outcome==N150_HARDWARE_PASSED) return false;
	switch (detail.cause) {
		case 1: // external GOP writer
		case 2: // unknown overlapping alias
		case 6: // protocol absent
			return report.firstFailure==N150_FAIL_SCANOUT_REVALIDATION
				&& report.failureStage==N150_FAIL_STAGE_ACQUIRE_PROFILE
				&& !report.v1.picture && !result.submitted && result.startup
				&& report.dmaTransition==N150_DMA_NOT_STARTED
				&& !x.cache.validFlags && !x.cache.reason;
		case 3: // authority can be lost before, during or after a comparison
			return true;
		case 4: // read failure
		case 5: // different pixels
			return report.v1.picture==2;
		default:
			return false;
	}
}
#endif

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
