// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#define RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#include <module.h>
#include <stdint.h>
// The module loader resolves this prefix to the packaged ELF add-on.
#define RENKU_N150_BOOT_EXERCISE "generic/n150_offscreen_review/candidate_boot_exercise/v1"
#include "CandidateBootResult.h"
struct n150_candidate_boot_exercise {
	module_info info;
	status_t (*start_once)();
	status_t (*report)(n150_candidate_result*);
};
// Independent, kernel-only endpoint. No new fields on exercise v1.
#define RENKU_N150_BOOT_TRACE "generic/n150_offscreen_review/candidate_final_trace/v1"
struct n150_candidate_boot_trace {
	module_info info;
	void (*emit)();
};
extern n150_candidate_boot_trace gN150BootTrace;
#endif
