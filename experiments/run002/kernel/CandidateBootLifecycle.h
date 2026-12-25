// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_LIFECYCLE_H
#define RENKU_RUN002_CANDIDATE_BOOT_LIFECYCLE_H
#include <stdint.h>
#include "PlatformEvidence.h"

// This is the provider's raw pre-merge view. The job result is validated
// separately. An old successful v1 image cannot overrule the first failure.
inline bool n150_candidate_clean_return(const n150_platform_status_v2& proof)
{
	const auto& detail=proof.v1;
	return n150_valid_platform_status_v1(detail) && n150_valid_platform_status_v2(proof)
		&& !proof.firstFailure && !proof.failureStage && !proof.nativeStatus
		&& proof.cleanupStatus==0 && proof.dmaTransition==N150_DMA_RESTORED
		&& detail.liveBoot && detail.parked && detail.restored && detail.picture==1
		&& !detail.failedEngine && detail.formatKnown && detail.selectedAw
		&& detail.phase==N150_COMPLETE;
}

// A local owner close can succeed while the platform has already reported
// retained backing/translation custody. In that case the outer module must
// keep its owner and provider references and refuse uninitialization.
inline int32_t n150_candidate_close_status(int32_t localCloseStatus,
	bool retained,int32_t busyStatus)
{
	return localCloseStatus==0 && retained ? busyStatus : localCloseStatus;
}
inline bool n150_candidate_release_handles(int32_t effectiveCloseStatus)
{
	return effectiveCloseStatus==0;
}
#endif
