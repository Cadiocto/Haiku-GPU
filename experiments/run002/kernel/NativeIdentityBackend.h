// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_KERNEL_IDENTITY_BACKEND_H
#define RENKU_RUN002_KERNEL_IDENTITY_BACKEND_H
#include "IdentityDmaOwner.h"
#include "NativeDisplayOwner.h"
#include "NativeScanout.h"
namespace n150_copy {
// Contract for a trusted platform owner, NOT a report or fresh read. It
// must forbid changes to relevant VT-d and platform sleep/power writers
// across the epoch. This candidate does not assume SMM is synchronized.
struct NativeVtdRetention {
	void* cookie;
	bool (*hold)(void*,uint64_t,const DmarLayout&,const NativeScanoutInfo&);
	bool (*live)(void*,uint64_t);
	bool (*drop)(void*,uint64_t);
};
class NativeIdentityBackend {
public:
	explicit NativeIdentityBackend(NativeVtdRetention owner) : fOwner(owner) {}
	NativeIdentityBackend(const NativeIdentityBackend&)=delete;
	NativeIdentityBackend& operator=(const NativeIdentityBackend&)=delete;
	IdentityBackend callbacks();
	uint64_t token() const { return fEpoch; }
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_LIVE_PORTS
	bool renderIdentity(uint64_t e,uint32_t& pci,uint32_t& subsystem,uint32_t& revision) {
		if (!scanoutStillHeld(e)) return false;
		pci=fScanout.pciIdentity;
		subsystem=fScanout.pciSubsystem;
		revision=fScanout.revision;
		return true;
	}
#endif
	bool present(uint64_t serial) {
		return scanoutStillHeld(fEpoch) && fDisplay->present && fDisplay->present(serial,fEpoch);
	}
#endif
	bool releaseLost() const { return fPutLost; }
	bool scanoutStillHeld(uint64_t,GgttSpan* active=nullptr);
	bool routeStillHeld(uint64_t e) {
		return e && e==fEpoch && fDisplay && fVtdHeld && fOwner.live(fOwner.cookie,e)
			&& fDisplay->check_display(e);
	}
	bool details(uint64_t e,NativeScanoutInfo& out) {
		if (!scanoutStillHeld(e)) return false;
		out=fScanout; return true;
	}
private:
	bool retain(IdentityInventory&);
	bool sample(uint64_t,const DmarLayout&,DrhdObservation*,size_t);
	bool release(uint64_t);
	const NativeVtdRetention fOwner;
	n150_display_owner_info* fDisplay=nullptr;
	NativeScanoutInfo fScanout{};
	DmarLayout fDmar{};
	uint64_t fEpoch=0;
	int32_t fAreas[2]{-1,-1};
	void* fRegisters[2]{};
	bool fVtdHeld=false,fPutLost=false;
};
}
#endif
