// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PLATFORM_REPORT_ACCESS_H
#define RENKU_RUN002_PLATFORM_REPORT_ACCESS_H
#include "PlatformEvidence.h"
#include <stdint.h>

// The read-only V4 consumer uses the same acquire/callback/release routine
// in the kernel report driver and host lifecycle tests. A successful acquire
// always pairs with exactly one release, even if the callback is absent or
// returns an error.
struct n150_platform_report_v4_access {
	void* cookie=nullptr;
	int32_t (*acquire)(void*,int32_t (**)(n150_platform_status_v4*))=nullptr;
	int32_t (*release)(void*)=nullptr;
};

inline int32_t n150_read_platform_v4_snapshot(
	const n150_platform_report_v4_access& access,n150_platform_status_v4& out,
	int32_t badValue,int32_t notSupported,int32_t badData)
{
	if (!access.acquire || !access.release) return badValue;
	int32_t (*snapshot)(n150_platform_status_v4*)=nullptr;
	const int32_t acquired=access.acquire(access.cookie,&snapshot);
	if (acquired!=0) return acquired;
	n150_platform_status_v4 local{};
	const int32_t status=snapshot ? snapshot(&local) : notSupported;
	const int32_t released=access.release(access.cookie);
	if (status!=0) return status;
	if (released!=0) return released;
	if (!n150_valid_presence_v4(local)) return badData;
	out=local;
	return 0;
}
#endif
