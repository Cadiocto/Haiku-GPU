// SPDX-License-Identifier: MIT
#include "../experiments/run002/owner/CandidateBootResult.h"
#include <cassert>
#include <cstdio>

int main()
{
	for (unsigned submitted=0;submitted<=3;++submitted)
		for (unsigned verified=0;verified<=3;++verified)
			for (unsigned flags=0;flags<8;++flags) {
				if (verified&~submitted) continue;
				n150_candidate_result r{};
				r.version=2; r.size=sizeof(r); r.elapsedUs=1;
				r.startup=flags&1 ? -1 : 0;
				r.teardown=flags&2 ? -1 : 0;
				r.submitted=submitted; r.verified=verified;
				if (verified&N150_EXEC_COPY) r.copy=N150_EXEC_JOB_VERIFIED;
				if (verified&N150_EXEC_FILL) r.fill=N150_EXEC_JOB_VERIFIED;
				r.outcome=n150_finish_outcome(r,bool(flags&4),bool(flags&2));
				assert(n150_valid_outcome(r));
				assert((r.outcome==N150_HARDWARE_PASSED)==(!(flags&3) && submitted==3 && verified==3));
				if (r.outcome!=N150_HARDWARE_PASSED) {
					r.outcome=N150_HARDWARE_PASSED;
					assert(!n150_valid_outcome(r));
				}
			}
	n150_candidate_result forged{};
	forged.version=2; forged.size=sizeof(forged); forged.outcome=N150_HARDWARE_PASSED;
	forged.submitted=forged.verified=N150_EXEC_BOTH;
	assert(!n150_valid_outcome(forged)); // forged masks without actual per-job statuses
	n150_candidate_result old{};
	old.version=1; old.size=48; old.outcome=2;
	assert(!n150_valid_outcome(old));
	n150_candidate_result uncertain{};
	uncertain.version=2; uncertain.size=sizeof(uncertain);
	uncertain.outcome=N150_QUARANTINED; uncertain.startup=-7; uncertain.teardown=-8;
	uncertain.copy=uncertain.fill=N150_EXEC_JOB_PUBLICATION_UNCERTAIN;
	assert(n150_valid_outcome(uncertain));
	uncertain.submitted=N150_EXEC_COPY;
	assert(!n150_valid_outcome(uncertain));
	uncertain.submitted=0; uncertain.verified=N150_EXEC_COPY;
	assert(!n150_valid_outcome(uncertain));
	// Teardown failure does not invalidate already-proven operation data.
	n150_candidate_result verifiedThenQuarantined{};
	verifiedThenQuarantined.version=2; verifiedThenQuarantined.size=sizeof(verifiedThenQuarantined);
	verifiedThenQuarantined.outcome=N150_QUARANTINED;
	verifiedThenQuarantined.startup=0; verifiedThenQuarantined.teardown=-1;
	verifiedThenQuarantined.submitted=verifiedThenQuarantined.verified=N150_EXEC_BOTH;
	verifiedThenQuarantined.copy=verifiedThenQuarantined.fill=N150_EXEC_JOB_VERIFIED;
	verifiedThenQuarantined.copyResult=verifiedThenQuarantined.fillResult=N150_EXEC_DATA_PASSED;
	assert(n150_valid_outcome(verifiedThenQuarantined));
	puts("PASS: missing profile/partial execution/timing/cleanup cannot report HARDWARE_PASSED");
}
