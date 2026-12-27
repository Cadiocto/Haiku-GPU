// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_CONTEXT_H
#define RENKU_RUN002_RCS_CONTEXT_H
#include "../GgttPlan.h"
#include "RcsStage.h"
namespace n150_copy {
constexpr unsigned kRcsContextPages=16;
constexpr unsigned kRcsGlobalPages=1+kRcsContextPages; // ring, ppHWSP + context pages
struct RcsContextProfile {
	uint16_t device;
	uint16_t subsystemVendor,subsystemDevice;
	uint8_t revision;
	bool graphics120,rcs0Primary,restoreWaQualified,auxInvalidateQualified,rpcsQualified;
	uint32_t rpcs;
};
// Fill one ring and one context from individually held pages. PPGTT and
// global address vectors are cross-checked before any mutation. CPU-only;
// a positive profile must come from the resident owner on this 46D4.
bool buildRcsContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,uint64_t batchVa,
	const DmaPage (&global)[kRcsGlobalPages],const DmaPage (&ppgtt)[kRcsVmPages]);
// Only the ring is immutable across execution. The context contains
// hardware-owned state and must never be compared to its preimage then.
bool validateRcsRing(const DmaPage& ring);
// Exact read-only image comparison while the context is still inactive.
bool validateRcsContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,
	const DmaPage (&global)[kRcsGlobalPages],const DmaPage (&ppgtt)[kRcsVmPages]);
}
#endif
