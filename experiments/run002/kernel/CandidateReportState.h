// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_REPORT_STATE_H
#define RENKU_RUN002_CANDIDATE_REPORT_STATE_H
#include "PlatformEvidence.h"
#include "../owner/CandidateBootResult.h"

// This production merge helper is shared by the report ioctl and host tests.
inline bool n150_merge_candidate_report(n150_platform_status_v2& details,
	const n150_candidate_result& result)
{
	if (!n150_valid_outcome(result)) return false;
	switch (result.outcome) {
		case N150_NOT_RUN: details.outcome=N150_REPORT_NOT_RUN; break;
		case N150_RUNNING: details.outcome=N150_REPORT_RUNNING; break;
		case N150_BLOCKED: details.outcome=N150_REPORT_BLOCKED; break;
		case N150_FAILED: details.outcome=N150_REPORT_FAILED; break;
		case N150_QUARANTINED: details.outcome=N150_REPORT_QUARANTINED; break;
		case N150_HARDWARE_PASSED: details.outcome=N150_REPORT_HARDWARE_PASSED; break;
		default: return false;
	}
	details.verification=result.outcome==N150_NOT_RUN ? N150_VERIFY_NOT_RUN
		: result.verified==N150_EXEC_BOTH ? N150_VERIFY_COMPLETE
		: result.verified ? N150_VERIFY_PARTIAL : N150_VERIFY_NONE;

	const bool publicationUncertain =
		result.copy==N150_EXEC_JOB_PUBLICATION_UNCERTAIN
		|| result.fill==N150_EXEC_JOB_PUBLICATION_UNCERTAIN;
	const bool operationRetired = result.submitted==N150_EXEC_BOTH
		&& (result.copy==N150_EXEC_JOB_VERIFIED || result.copy==N150_EXEC_JOB_MISMATCH
			|| result.copy==N150_EXEC_JOB_CLEANUP_PENDING)
		&& (result.fill==N150_EXEC_JOB_VERIFIED || result.fill==N150_EXEC_JOB_MISMATCH
			|| result.fill==N150_EXEC_JOB_CLEANUP_PENDING);
	if (publicationUncertain) {
		// The definite submitted mask remains zero. Uncertainty is not NONE.
		details.gpuSubmission=N150_GPU_UNCERTAIN;
	} else if (operationRetired) {
		details.gpuSubmission=N150_GPU_RETIRED;
	} else if (result.submitted) {
		// submit() returned Submitted, but retirement was not proven.
		details.gpuSubmission=N150_GPU_PUBLISHED;
	} else {
		details.gpuSubmission=N150_GPU_NONE;
	}

	// The producer must supply a typed verification failure. This merger
	// never invents or normalizes a missing first-failure tuple.
	return n150_valid_platform_status_v2(details);
}
#endif
