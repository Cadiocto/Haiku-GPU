// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#define RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#include <module.h>
#include <stdint.h>
#define RENKU_N150_BOOT_EXERCISE "generic/n150_candidate_boot_exercise/v1"
#include "CandidateBootResult.h"
struct n150_candidate_boot_exercise {
	module_info info;
	status_t (*start_once)();
	status_t (*report)(n150_candidate_result*);
};
#endif
