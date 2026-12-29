// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_FORCEWAKE_H
#define RENKU_RUN002_NATIVE_FORCEWAKE_H
#include "PrivatePpgtt.h"
#include "TransitionClock.h"
namespace n150_copy {
struct BcsOriginal;
struct RcsClockSource;
// The session owns all three read-only regions until release returns.
// A null image is permitted only for an unactivated, no-work lease.
struct ClosingView {
	const BcsOriginal* image=nullptr;
	const volatile uint32_t* gt=nullptr;
	const volatile uint32_t* bcs=nullptr;
	const volatile uint32_t* domain=nullptr;
};
struct NativePowerOwner {
	TransitionClock* cookie;
	// Separate PCI/PM owner of this BAR0 and epoch. Never derived from a
	// snapshot or from the software display publisher alone.
	bool (*live)(void*,uint64_t,DmaRange);
};
static_assert(sizeof(NativePowerOwner)==2*sizeof(void*));
struct NativeWakeProfile {
	uint16_t device;
	uint8_t revision;
	bool primaryGtAndRenderVerified;
};
// Scoped forcewake for steady-state access only. Not a reset-domain group,
// not safe for a GT/BCS reset, and not a media power provider.
class NativeForcewake {
public:
	explicit NativeForcewake(NativePowerOwner o) : fOwner(o) {}
	NativeForcewake(const NativeForcewake&)=delete;
	NativeForcewake& operator=(const NativeForcewake&)=delete;
	int32_t acquire(DmaRange regs,uint64_t epoch,NativeWakeProfile);
	bool held(uint64_t epoch);
#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_RCS)
	bool sampleRcsClock(uint64_t epoch,RcsClockSource&);
#endif
	int32_t release(uint64_t epoch,bool knownIdle,
		ClosingView view={});
	bool quarantined() const { return fLost; }
	TransitionClock& clock() { return fOwner.cookie ? *fOwner.cookie : fLocal; }
private:
	bool live() const;
	bool step(unsigned,bool,ClosingView view={});
	bool ack(unsigned,bool&);
	bool readRegister(unsigned,uint32_t,uint32_t&) const;
	bool writeRegister(unsigned,uint32_t,uint32_t);
	int32_t unmap();
	const NativePowerOwner fOwner;
	TransitionClock fLocal{}; // standalone lease without a platform handoff
	DmaRange fRegs{};
	uint64_t fEpoch=0;
	int32_t fAreas[3]{-1,-1,-1};
	void* fMaps[3]{};
	unsigned fAttempts=0;
	bool fHeld=false,fLost=false;
	bool fWritable[3]{};
};
}
#endif
