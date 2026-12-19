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
				r.version=2; r.size=sizeof(r);
				r.startup=flags&1 ? -1 : 0;
				r.teardown=flags&2 ? -1 : 0;
				r.submitted=submitted; r.verified=verified;
				r.outcome=n150_finish_outcome(r,bool(flags&4),bool(flags&2));
				assert(n150_valid_outcome(r));
				assert((r.outcome==N150_HARDWARE_PASSED)==(!(flags&3) && submitted==3 && verified==3));
				if (r.outcome!=N150_HARDWARE_PASSED) {
					r.outcome=N150_HARDWARE_PASSED;
					assert(!n150_valid_outcome(r));
				}
			}
	n150_candidate_result old{};
	old.version=1; old.size=48; old.outcome=2;
	assert(!n150_valid_outcome(old));
	puts("PASS: missing profile/partial execution/timing/cleanup cannot report HARDWARE_PASSED");
}
