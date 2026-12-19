// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_BCS_DEVICE_STATE_H
#define RENKU_RUN002_BCS_DEVICE_STATE_H
#include <stdint.h>
namespace n150_copy {
// Register semantics: Linux i915 v6.6 intel_engine_regs.h and
// intel_execlists_submission.c. Idle is not a completion receipt.
struct BcsDeviceState {
	uint32_t elsq,graphicsMode,miMode,ringCtl,eir,esr;
	bool accessible() const
	{
		return elsq!=UINT32_MAX && graphicsMode!=UINT32_MAX && miMode!=UINT32_MAX
			&& ringCtl!=UINT32_MAX && eir!=UINT32_MAX && esr!=UINT32_MAX;
	}
	bool noFault() const { return accessible() && !eir && !esr; }
	bool inactive() const
	{
		constexpr uint32_t queuedOrActive=(7U<<2)|(3U<<14)|(3U<<17);
		return noFault() && (miMode&(1u<<9)) && !(elsq&queuedOrActive);
	}
	bool execlistsIdle() const
	{
		return inactive() && (graphicsMode&(1u<<3)) && !(miMode&(1u<<8));
	}
	bool same(const BcsDeviceState& b) const
	{
		return elsq==b.elsq && graphicsMode==b.graphicsMode && miMode==b.miMode
			&& ringCtl==b.ringCtl && eir==b.eir && esr==b.esr;
	}
};
}
#endif
