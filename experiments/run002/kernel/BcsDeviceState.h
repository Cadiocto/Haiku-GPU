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
		// Gen12 EL_STATUS_LO includes both pending indicators, not
		// just the selected/valid EQ and preemption bits. Retain the
		// conservative switch-reason exclusions on this cold profile.
		constexpr uint32_t queuedOrActive=(1U<<30)|(1U<<7)|(15U<<1)|(3U<<14)|(3U<<17);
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

// Private platform contract v5. No address or ownership input from userland.
// Only the native queue can request a park, after verified retirement
// or a closed SQ with no LOAD and the exact disabled entry ring. A nonzero START is never inferred from the current MMIO value.
enum class ParkPurpose : uint32_t { Cache, Activate, Restore, CacheRestore, SealReturn };

struct RingRegisters {
	uint32_t start=0, head=0, tail=0, ctl=0;
	bool same(const RingRegisters& r) const {
		return start==r.start && head==r.head && tail==r.tail && ctl==r.ctl;
	}
	bool disabledEmpty() const {
		return !(ctl&1) && start!=UINT32_MAX && head!=UINT32_MAX && tail!=UINT32_MAX
			&& (head&0x1ffffc)==(tail&0x1ffff8);
	}
};

struct BcsReturn {
	uint64_t epoch=0;
	uint32_t start=0, tail=0;
	RingRegisters before{}, after{};
	uint32_t graphics=0, oldGraphics=0, oldStop=0, elsq=0;
	bool valid(uint64_t e) const {
		if (!e || e!=epoch || !start || (start&4095) || !tail || tail>=4096
			|| (tail&7) || !before.disabledEmpty() || !(graphics&8)
			|| graphics==UINT32_MAX || (oldStop&~256u) || elsq==UINT32_MAX
			|| (oldGraphics&~8u) || (after.ctl&1 && !oldGraphics)) return false;
		// Case 0: exact unchanged, disabled pre-LOAD tuple. Otherwise the
		// precise, unwrapped one-page BCS0 ring and its *submitted* tail.
		return after.same(before) || (after.start==start && after.head==tail
			&& after.tail==tail && (after.ctl==0 || after.ctl==1));
	}
	bool matches(const BcsDeviceState& state,const RingRegisters& ring,
		bool originalMode) const {
		return state.inactive() && state.elsq==elsq && state.ringCtl==after.ctl
			&& state.graphicsMode==(originalMode ? ((graphics&~8u)|oldGraphics) : graphics)
			&& after.same(ring);
	}
};
static_assert(sizeof(BcsReturn)==64);
}
#endif
