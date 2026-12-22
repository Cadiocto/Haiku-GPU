// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_LIFECYCLE_H
#define RENKU_RUN002_CANDIDATE_BOOT_LIFECYCLE_H
#include <stdint.h>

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
