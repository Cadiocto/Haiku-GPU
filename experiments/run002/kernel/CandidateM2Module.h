// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_M2_MODULE_H
#define RENKU_RUN002_CANDIDATE_M2_MODULE_H
#include <module.h>
#include "CandidateM2.h"
#ifdef N150_TL17_LIVE
#define RENKU_N150_BOOT_M2 "generic/n150_offscreen_review/candidate_m2/v2"
#else
#define RENKU_N150_BOOT_M2 "generic/n150_offscreen_review/candidate_m2/v1"
#endif
struct n150_candidate_boot_m2 {
	module_info info;
	status_t (*snapshot)(n150_m2_record*);
};
extern n150_candidate_boot_m2 gN150BootM2;
#endif
