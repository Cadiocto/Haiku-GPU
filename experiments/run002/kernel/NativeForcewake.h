// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_FORCEWAKE_H
#define RENKU_RUN002_NATIVE_FORCEWAKE_H
#include "PrivatePpgtt.h"
namespace n150_copy {
struct NativePowerOwner {
	void* cookie;
	// Separate PCI/PM owner of this BAR0 and epoch. Never derived from a
	// snapshot or from the software display publisher alone.
	bool (*live)(void*,uint64_t,DmaRange);
};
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
	int32_t release(uint64_t epoch,bool knownIdle);
	bool quarantined() const { return fLost; }
private:
	bool live() const;
	bool step(unsigned,bool,uint64_t&);
	bool ack(unsigned,bool&);
	bool readRegister(unsigned,uint32_t,uint32_t&) const;
	bool writeRegister(unsigned,uint32_t,uint32_t);
	int32_t unmap();
	const NativePowerOwner fOwner;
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
