// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/CandidateReportState.h"
#include "../experiments/run002/kernel/FirstFailure.h"
#include "../experiments/run002/owner/CandidateContractGate.h"
#include <assert.h>
#include <stdio.h>

static n150_platform_status_v2 base()
{
	n150_platform_status_v2 s{};
	s.v1.version=1; s.version=2; s.size=sizeof(s);
	s.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	s.outcome=N150_REPORT_NOT_RUN;
	return s;
}
int main()
{
	assert(n150_candidate_contract_callbacks_complete(true,true,true,true,true,true,true,true));
	assert(!n150_candidate_contract_callbacks_complete(true,true,true,true,true,true,false,true));
	assert(!n150_candidate_contract_callbacks_complete(true,true,true,true,true,true,true,false));
	// Provider status storage -> production report merge -> validator.
	auto uncertain=base();
	assert(n150_refuse_first_failure(uncertain,N150_FAIL_STAGE_DMA_TRANSITION,
		N150_FAIL_GPU_SUBMISSION_UNCERTAIN,-7)==-7);
	uncertain.cleanupStatus=-8;
	uncertain.dmaTransition=N150_DMA_QUARANTINED;
	n150_candidate_result candidate{};
	candidate.version=2; candidate.size=sizeof(candidate);
	candidate.startup=-7; candidate.teardown=-8;
	candidate.outcome=N150_QUARANTINED;
	candidate.copy=candidate.fill=N150_EXEC_JOB_PUBLICATION_UNCERTAIN;
	auto missingVersion=uncertain;
	missingVersion.v1.version=0;
	assert(!n150_merge_candidate_report(missingVersion,candidate));
	assert(n150_merge_candidate_report(uncertain,candidate));
	assert(uncertain.outcome==N150_REPORT_QUARANTINED);
	assert(uncertain.gpuSubmission==N150_GPU_UNCERTAIN);
	assert(uncertain.verification==N150_VERIFY_NONE);
	assert(candidate.submitted==0 && candidate.verified==0);

	// Definitely submitted, but polling did not prove retirement.
	auto published=base();
	assert(n150_refuse_first_failure(published,N150_FAIL_STAGE_DMA_TRANSITION,
		N150_FAIL_GPU_RETIREMENT_UNCERTAIN,-9)==-9);
	published.cleanupStatus=-8;
	published.dmaTransition=N150_DMA_QUARANTINED;
	candidate.copy=candidate.fill=N150_EXEC_JOB_QUARANTINE;
	candidate.submitted=N150_EXEC_BOTH;
	candidate.verified=0; candidate.outcome=N150_QUARANTINED;
	assert(n150_merge_candidate_report(published,candidate));
	assert(published.gpuSubmission==N150_GPU_PUBLISHED);
	assert(published.verification==N150_VERIFY_NONE);

	// Submit was definite, poll proved retirement, but release cleanup failed.
	// Use a fresh first-failure tuple: the error is CLEANUP_FAILED, not retirement uncertainty.
	auto cleanupPending=base();
	assert(n150_refuse_first_failure(cleanupPending,N150_FAIL_STAGE_CLEANUP,
		N150_FAIL_CLEANUP_FAILED,-10)==-10);
	cleanupPending.cleanupStatus=-11;
	cleanupPending.dmaTransition=N150_DMA_QUARANTINED;
	candidate.copy=candidate.fill=N150_EXEC_JOB_CLEANUP_PENDING;
	assert(n150_merge_candidate_report(cleanupPending,candidate));
	assert(cleanupPending.gpuSubmission==N150_GPU_RETIRED);
	assert(cleanupPending.outcome==N150_REPORT_QUARANTINED);

	// A data mismatch after retirement is a typed FAILED result.
	auto mismatch=base();
	assert(n150_refuse_first_failure(mismatch,N150_FAIL_STAGE_GPU_VERIFICATION,
		N150_FAIL_GPU_DATA_MISMATCH,-1)==-1);
	mismatch.dmaTransition=N150_DMA_RESTORED;
	mismatch.cleanupStatus=0;
	candidate.outcome=N150_FAILED;
	candidate.startup=0; candidate.teardown=0; candidate.elapsedUs=100;
	candidate.submitted=N150_EXEC_BOTH; candidate.verified=0;
	candidate.copy=candidate.fill=N150_EXEC_JOB_MISMATCH;
	candidate.copyResult=candidate.fillResult=1;
	assert(n150_merge_candidate_report(mismatch,candidate));
	assert(mismatch.gpuSubmission==N150_GPU_RETIRED);
	assert(mismatch.firstFailure==N150_FAIL_GPU_DATA_MISMATCH);
	assert(mismatch.failureStage==N150_FAIL_STAGE_GPU_VERIFICATION);
	assert(mismatch.nativeStatus==-1);
	assert(mismatch.verification==N150_VERIFY_NONE);

	// A later close failure can retain the data checks only if DMA was
	// restored. Raw CleanupPending observations above remain admissible.
	auto retained=mismatch;
	auto checked=candidate;
	checked.teardown=retained.cleanupStatus=-11;
	checked.outcome=N150_QUARANTINED;
	assert(n150_merge_candidate_report(retained,checked));
	retained.dmaTransition=N150_DMA_QUARANTINED;
	assert(n150_valid_platform_status_v2(retained));
	assert(!n150_merge_candidate_report(retained,checked));

	// Only retirement + both verified results + restored DMA + cleanup passes.
	auto pass=base();
	pass.v1.parked=pass.v1.restored=pass.v1.picture=1;
	pass.dmaTransition=N150_DMA_RESTORED;
	pass.cleanupStatus=0;
	candidate.outcome=N150_HARDWARE_PASSED;
	candidate.copy=candidate.fill=N150_EXEC_JOB_VERIFIED;
	candidate.copyResult=candidate.fillResult=N150_EXEC_DATA_PASSED;
	candidate.submitted=candidate.verified=N150_EXEC_BOTH;
	candidate.startup=0; candidate.teardown=0; candidate.elapsedUs=100;
	assert(n150_merge_candidate_report(pass,candidate));
	assert(pass.gpuSubmission==N150_GPU_RETIRED);
	assert(pass.verification==N150_VERIFY_COMPLETE);
	assert(pass.outcome==N150_REPORT_HARDWARE_PASSED);

	auto malformed=base();
	malformed.outcome=N150_REPORT_FAILED;
	malformed.verification=N150_VERIFY_NONE;
	assert(!n150_valid_platform_status_v2(malformed));
	puts("PASS: CP37 report merge preserves uncertain, published, retired and verified states");
	return 0;
}
