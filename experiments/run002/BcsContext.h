// SPDX-License-Identifier: MIT
// Gen12LP register list and indirect restore shape adapted from the MIT
// IntelN100ContextImage in chevydan6/renkuos-native-alder-lake-n @ 9fc9d65.
// Layout reference Linux v6.6 intel_lrc.c; the 46D1 test is not 46D4 proof.
#ifndef RENKU_RUN002_BCS_CONTEXT_H
#define RENKU_RUN002_BCS_CONTEXT_H
#include "BcsDispatch.h"

namespace n150_copy {
struct KernelBcsContextProfile {
	uint16_t device;
	uint8_t revision;
	bool mainGtGen12Lp, indirectBcs0Verified, auxPolicyVerified;
	bool colorBltVerified=false;
	bool coldModeTransitionVerified=false;
};
bool buildBcs0Context(const KernelBcsContextProfile&,const BcsLease&,
	const GgttPlan&,uint64_t root,RingTails,const DmaPage (&global)[7]);
}
#endif
