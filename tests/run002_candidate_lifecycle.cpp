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
	return 0;
}
