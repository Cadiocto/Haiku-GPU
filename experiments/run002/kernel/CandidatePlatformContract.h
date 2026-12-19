// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_PLATFORM_CONTRACT_H
#define RENKU_RUN002_CANDIDATE_PLATFORM_CONTRACT_H
#include <module.h>
#include "Qualified46d4.h"
#define RENKU_N150_PLATFORM_CONTRACT "generic/n150_platform_46d4_contract/v1"

// Provider is held by the profile module until close. On missing provider
// report BLOCKED. retain() false takes no new authority; release() failures
// retain the contract. check() is non-mutating and valid under the held owner.
struct n150_platform_contract_info {
	module_info info;
	status_t (*describe)(n150_copy::Qualified46d4*);
	status_t (*retain)(uint64_t epoch,const n150_copy::Qualified46d4*);
	bool (*check)(uint64_t epoch);
	status_t (*release)(uint64_t epoch);
};
#endif
