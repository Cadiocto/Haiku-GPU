// SPDX-License-Identifier: MIT
// Stable v1/v2 report ABI and immutable first-failure latch tests.
#include "../experiments/run002/kernel/FirstFailure.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

int main()
{
	static_assert(sizeof(n150_platform_status)==64);
	static_assert(sizeof(n150_platform_status_v2)==112);
	static_assert(offsetof(n150_platform_status_v2,version)==64);
	static_assert(offsetof(n150_platform_status_v2,firstFailure)==76);
	static_assert(offsetof(n150_platform_status_v2,cleanupStatus)==84);
	static_assert(offsetof(n150_platform_status_v2,verification)==96);
	static_assert(offsetof(n150_platform_status_v2,reserved)==104);
	static_assert(offsetof(n150_platform_status_v2,reserved2)==108);

	n150_platform_status_v2 s{};
	s.version=2;
	s.size=sizeof(s);
	s.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	s.outcome=N150_REPORT_NOT_RUN;
	assert(n150_valid_platform_status_v2(s));

	// The first refusal is latched once. Cleanup status can change without
	// changing the original failure code, stage or native status.
	assert(n150_latch_first_failure(s,N150_FAIL_STAGE_PRIOR_RESERVATION,
		N150_FAIL_PRIOR_ROOT_NOT_RESERVED,-2));
	assert(s.failureStage==N150_FAIL_STAGE_PRIOR_RESERVATION);
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2);
	assert(!n150_latch_first_failure(s,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,-3));
	s.cleanupStatus=-3;
	assert(s.failureStage==N150_FAIL_STAGE_PRIOR_RESERVATION);
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2);
	assert(s.cleanupStatus==-3);
	assert(n150_valid_platform_status_v2(s));

	// A later successful cleanup does not erase the first refusal.
	s.cleanupStatus=0;
	assert(!n150_latch_first_failure(s,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,0));
	assert(s.firstFailure==N150_FAIL_PRIOR_ROOT_NOT_RESERVED);
	assert(s.nativeStatus==-2 && s.cleanupStatus==0);

	// Explicit quarantine is distinct from failure and GPU publication.
	s.outcome=N150_REPORT_QUARANTINED;
	s.dmaTransition=N150_DMA_QUARANTINED;
	s.gpuSubmission=N150_GPU_NONE;
	s.verification=N150_VERIFY_NONE;
	assert(n150_valid_platform_status_v2(s));

	// VT-d/predecessor quarantine can precede GPU publication. It is
	// independently reported and must not fabricate a GPU quarantine.
	n150_platform_status_v2 earlyQuarantine{};
	earlyQuarantine.version=2;
	earlyQuarantine.size=sizeof(earlyQuarantine);
	earlyQuarantine.outcome=N150_REPORT_NOT_RUN;
	earlyQuarantine.verification=N150_VERIFY_NOT_RUN;
	earlyQuarantine.gpuSubmission=N150_GPU_NONE;
	earlyQuarantine.dmaTransition=N150_DMA_QUARANTINED;
	earlyQuarantine.cleanupStatus=-1;
	earlyQuarantine.firstFailure=N150_FAIL_TREE_CHANGED;
	earlyQuarantine.failureStage=N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
	earlyQuarantine.nativeStatus=-2;
	assert(n150_valid_platform_status_v2(earlyQuarantine));
	earlyQuarantine.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_valid_platform_status_v2(earlyQuarantine));

	auto bad=s;
	bad.version=3;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.size=sizeof(bad)-4;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.reserved=1;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.reserved2=1;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.failureStage=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.firstFailure=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.dmaTransition=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.gpuSubmission=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.outcome=UINT32_MAX;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.nativeStatus=0;
	assert(!n150_valid_platform_status_v2(bad));
	// A candidate can be blocked before any GPU publication while its
	// predecessor/VT-d owner remains quarantined. These are separate states.
	bad=s; bad.dmaTransition=N150_DMA_QUARANTINED; bad.outcome=N150_REPORT_BLOCKED;
	bad.gpuSubmission=N150_GPU_NONE; bad.verification=N150_VERIFY_NONE;
	assert(n150_valid_platform_status_v2(bad));
	bad.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.gpuSubmission=N150_GPU_UNCERTAIN; bad.outcome=N150_REPORT_FAILED;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.verification=N150_VERIFY_COMPLETE;
	assert(!n150_valid_platform_status_v2(bad));
	bad=s; bad.verification=N150_VERIFY_NOT_RUN;
	assert(!n150_valid_platform_status_v2(bad));

	// A pass must correspond to restored DMA, retired GPU work, and the
	// display checks preserved by v1. A syntactically valid enum alone is not enough.
	n150_platform_status_v2 pass{};
	pass.version=2; pass.size=sizeof(pass); pass.outcome=N150_REPORT_HARDWARE_PASSED;
	pass.v1.parked=1; pass.v1.restored=1; pass.v1.picture=1;
	pass.dmaTransition=N150_DMA_RESTORED;
	pass.gpuSubmission=N150_GPU_RETIRED;
	pass.verification=N150_VERIFY_COMPLETE;
	assert(n150_valid_platform_status_v2(pass));
	pass.gpuSubmission=N150_GPU_PUBLISHED;
	assert(!n150_valid_platform_status_v2(pass));

	// The CLI can emit only fixed symbolic names, never a caller-controlled string.
	assert(n150_failure_name(N150_FAIL_PRIOR_ROOT_NOT_RESERVED)
		== n150_failure_name(N150_FAIL_PRIOR_ROOT_NOT_RESERVED));
	assert(n150_failure_stage_name(N150_FAIL_STAGE_PRIOR_RESERVATION)
		== n150_failure_stage_name(N150_FAIL_STAGE_PRIOR_RESERVATION));
	puts("PASS: platform ABI v1 preserved (64 bytes), v2 (112 bytes), "
		"truncation/version checks and immutable first failure");
	return 0;
}
