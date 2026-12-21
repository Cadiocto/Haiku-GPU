// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_FIRST_FAILURE_H
#define RENKU_RUN002_FIRST_FAILURE_H
#include "PlatformEvidence.h"

// Called while the platform owner's status lock is held. Returns true only
// for the first failure of this boot attempt. Cleanup updates are deliberately
// separate and cannot modify these fields.
inline bool n150_latch_first_failure(n150_platform_status_v2& status,
	uint32_t stage,uint32_t failure,int32_t nativeStatus)
{
	if (!failure || status.firstFailure) return false;
	if (stage==N150_FAIL_STAGE_NONE || stage>N150_FAIL_STAGE_GPU_VERIFICATION
		|| failure>N150_FAIL_GPU_DATA_MISMATCH)
		return false;
	status.failureStage=stage;
	status.firstFailure=failure;
	status.nativeStatus=nativeStatus ? nativeStatus : -1;
	return true;
}
inline int32_t n150_refuse_first_failure(n150_platform_status_v2& status,
	uint32_t stage,uint32_t failure,int32_t nativeStatus)
{
	n150_latch_first_failure(status,stage,failure,nativeStatus);
	return nativeStatus;
}
#endif
