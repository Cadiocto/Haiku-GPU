// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_PLATFORM_CONTRACT_H
#define RENKU_RUN002_CANDIDATE_PLATFORM_CONTRACT_H
#include <module.h>
#include "Qualified46d4.h"
#include "NativeTranslatedDma.h"
#define RENKU_N150_PLATFORM_CONTRACT "generic/n150_platform_46d4_contract/v9"

// Provider is held by the profile module until close. On missing provider
// report BLOCKED. retain() false takes no new authority; release() failures
// retain the contract. check() is non-mutating and valid under the held owner.
struct n150_platform_contract_info {
	module_info info;
	status_t (*describe)(n150_copy::Qualified46d4*);
	status_t (*retain)(uint64_t epoch,const n150_copy::Qualified46d4*);
	bool (*check)(uint64_t epoch);
	status_t (*release)(uint64_t epoch);
	// Must return a complete translated handoff. No identity-DMA fallback
	// is allowed in the candidate Live.
	status_t (*translation)(n150_copy::NativeTranslatedHandoff*);
	status_t (*diagnostics)(n150_platform_status*);
	status_t (*diagnosticsV2)(n150_platform_status_v2*);
	void (*latchFailure)(uint32_t stage,uint32_t code,int32_t nativeStatus);
	status_t (*scanoutDetail)(n150_scanout_detail*)=nullptr;
};

#ifdef N150_DESKTOP_SESSION
#include "NativeVcsParkLease.h"
#include "NativeRcsParkLease.h"
#define RENKU_N150_PEER_CONTROL "generic/n150_platform_46d4_contract/peer/v2"
struct n150_peer_control {
	module_info info;
	volatile uint32_t* (*pause)(uint64_t,unsigned,const n150_copy::BcsPause&);
	bool (*held)(uint64_t,unsigned);
	bool (*resume)(uint64_t,unsigned,const n150_media::VcsParkReturn*,const n150_copy::RcsParkReturn*);
	bool (*renderPower)(uint64_t,n150_copy::RenderPower&);
};
#endif
// Separate read-only module. It cannot grant an engine lease or submit work.
#define RENKU_N150_PLATFORM_REPORT_V3 "generic/n150_platform_46d4_contract/report/v3"
struct n150_platform_report_info {
	module_info info;
	status_t (*snapshot)(n150_platform_status_v3*);
};
#define RENKU_N150_PLATFORM_REPORT_V4 "generic/n150_platform_46d4_contract/report/v4"
struct n150_platform_report_v4_info {
	module_info info;
	status_t (*snapshot)(n150_platform_status_v4*);
};
#endif
