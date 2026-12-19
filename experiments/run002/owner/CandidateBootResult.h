// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_RESULT_H
#define RENKU_RUN002_CANDIDATE_BOOT_RESULT_H
#include <stdint.h>
#define RENKU_N150_READ_BOOT_RESULT UINT32_C(0x4e313501)
#define RENKU_N150_BOOT_RESULT_VERSION UINT32_C(1)
struct n150_candidate_result {
	uint32_t version,size;
	int32_t startup,teardown;
	uint32_t phase,copy,fill; // phase: 0 not run, 1 running, 2 complete, 3 retained
	uint32_t copyResult,fillResult,reserved;
	uint64_t elapsedUs;
};
#ifdef __cplusplus
static_assert(sizeof(n150_candidate_result)==48);
#endif
#endif
