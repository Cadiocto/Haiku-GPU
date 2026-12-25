// SPDX-License-Identifier: MIT
// Narrow policy regression for retained=true followed by owner.close()==B_OK.
// This does not instantiate kernel CandidateEngineOwner or issue GPU work.
#include "../experiments/run002/kernel/CandidateBootLifecycle.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main()
{
	constexpr int32_t B_OK_VALUE=0;
	constexpr int32_t B_BUSY_VALUE=-16;
	bool retained=true;
	bool ownerHeld=true;
	bool providerHeld=true;
	bool backingHeld=true;
	bool translationHeld=true;
	bool oneShotTried=true;
	unsigned submitCallbacks=0;

	// Exact requested order: retention already exists, then local close says OK.
	const int32_t ownerClose=B_OK_VALUE;
	const int32_t teardown=n150_candidate_close_status(ownerClose,retained,B_BUSY_VALUE);
	if (n150_candidate_release_handles(teardown)) {
		ownerHeld=false;
		providerHeld=false;
		backingHeld=false;
		translationHeld=false;
	}
	const int32_t moduleUninit=(ownerHeld || providerHeld) ? B_BUSY_VALUE : B_OK_VALUE;
	const bool secondAttemptAllowed=!oneShotTried;

	assert(ownerClose==B_OK_VALUE);
	assert(teardown==B_BUSY_VALUE);
	assert(retained);
	assert(ownerHeld && providerHeld);
	assert(backingHeld && translationHeld);
	assert(moduleUninit==B_BUSY_VALUE);
	assert(!secondAttemptAllowed);
	assert(submitCallbacks==0);
	puts("PASS: retained owner survives successful local close; no release/retry/submit");
	n150_platform_status_v2 clean{};
	clean.version=2; clean.size=sizeof clean; clean.dmaTransition=N150_DMA_RESTORED;
	auto& v=clean.v1;
	v.version=v.liveBoot=v.parked=v.restored=v.picture=v.formatKnown=1;
	v.selectedAw=2; v.phase=N150_COMPLETE;
	assert(n150_candidate_clean_return(clean));
	for (int failure=0;failure<10;++failure) {
		auto proof=clean;
		switch (failure) {
			case 0:
				proof.firstFailure=N150_FAIL_SCANOUT_REVALIDATION;
				proof.failureStage=N150_FAIL_STAGE_DMA_RESTORE;
				proof.nativeStatus=-1;
				break;
			case 1: proof.cleanupStatus=-1; break;
			case 2: proof.cleanupStatus=N150_NATIVE_STATUS_UNSET; break;
			case 3: proof.v1.picture=2; break;
			case 4: proof.v1.picture=0; break;
			case 5: proof.v1.failedEngine=1; break;
			case 6: proof.v1.restored=0; break;
			case 7: proof.dmaTransition=N150_DMA_ACTIVE; break;
			case 8: proof.v1.version=2; break;
			case 9: proof.v1.phase=N150_UNPARK; break;
		}
		assert(!n150_candidate_clean_return(proof));
	}
	puts("PASS: end-to-end pass gate rejects 10 inconsistent or incomplete returns");
	return 0;
}
