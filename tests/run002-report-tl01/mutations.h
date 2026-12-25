// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_REPORT_MUTATIONS_H
#define RENKU_RUN002_REPORT_MUTATIONS_H
#include "CandidateReportState.h"

// Corrupt only the copy delivered to the consumer, after the ioctl succeeds.
// Numbers 1 and 2 are the original refusal controls, 3..7 are the TL probes.
inline void mutateReport(int fault, unsigned long op, void* out)
{
	using namespace n150_copy;
	if (op==RENKU_N150_READ_BOOT_RESULT) {
		auto& r=*static_cast<n150_candidate_result*>(out);
		if (fault==5) r.copy=N150_EXEC_JOB_VERIFIED;
		if (fault==8) r.fill=N150_EXEC_JOB_VERIFIED;
	}
	if (op!=RENKU_N150_READ_PLATFORM_V4) return;
	auto& c=static_cast<n150_platform_status_v4*>(out)->cache;
	switch (fault) {
		case 1: c.item=CACHE_ITEM_MOCS3; break;
		case 2: c.nativeStatus=-12345; break;
		case 3: c.validFlags|=CACHE_VALID_SELECTED_PAT; c.selectedPat=0; break;
		case 4: c.validFlags&=~CACHE_VALID_EPOCH; break;
		case 6:
			c.reason=CACHE_POLICY_NONE;
			c.stage=CACHE_STAGE_NONE;
			c.item=CACHE_ITEM_NONE;
			c.nativeStatus=0;
			break;
		case 7:
			c.validFlags&=~CACHE_VALID_OWNER_CHECK;
			c.ownerState=CACHE_OWNER_UNKNOWN;
			break;
	}
}
#endif
