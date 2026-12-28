// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_DMA_H
#define RENKU_RUN002_NATIVE_RCS_DMA_H
#include "NativeTranslatedDma.h"
#include "PinnedRcsMemory.h"

namespace n150_copy {

// Private RCS platform hooks. Both refer to the SAME retained epoch as the
// NativeTranslatedDma route. exclusive covers the engine and its GGTT grant.
// detached proves all 18 PTEs and HWS binding are absent before setup and
// after rollback. Neither callback is a completion or an idle indication.
struct RcsDmaGuard {
	void* cookie;
	bool (*exclusive)(void*,uint64_t);
	bool (*detached)(void*,uint64_t);
};

// Device address is provisional until the image has sealed the domain.
// Only the resident owner can use it for the separate engine HWSP slot.
struct RcsDmaPlan {
	DmaOwner image;
	CopyMemoryPolicy policy;
	const volatile uint64_t* hwsp;
	uint64_t statusDma;
};

// One retained platform epoch, one native translation transaction. The
// context ppHWSP remains part of the ordinary 33-page PinnedRcsMemory.
// The engine HWSP must be pinned before constructing RcsKernelBinding and
// attached to the same remapper before its one seal. No MMIO or GGTT here.
// Keep this object and all providers resident until cancel/clear succeeds.
class NativeRcsDma {
public:
	NativeRcsDma(NativeTranslatedDma& route,RcsDmaGuard guard)
		: fRoute(route),fOwner(route.callbacks()),fGuard(guard) {}
	NativeRcsDma(const NativeRcsDma&)=delete;
	NativeRcsDma& operator=(const NativeRcsDma&)=delete;
	status_t prepare(uint64_t epoch,RcsDmaPlan&);
	// Before PinnedRcsMemory claims the plan only. Afterwards its clear()
	// owns rollback. Caller still holds the outer platform and VT-d leases.
	bool cancel();
	bool refreshStatus(uint64_t epoch);
	// A plan is an exact capability for one still-unclaimed backing.
	bool prepared(uint64_t epoch,const RcsDmaPlan&);
private:
	enum class State { Fresh, Prepared, Mapping, Active, Cleanup, Done };
	bool exclusive() const;
	bool claim();
	bool map(uint64_t,uint64_t&,bool);
	bool seal();
	bool live();
	bool ready() const;
	bool drop();
	bool unwind();
	NativeTranslatedDma& fRoute;
	const DmaOwner fOwner;
	const RcsDmaGuard fGuard;
	uint64_t fEpoch=0,fPhysical=0;
	DmaPage fStatus{};
	RcsDmaPlan fPlan{};
	area_id fArea=-1;
	State fState=State::Fresh;
	unsigned fMapped=0;
	bool fBusy=false,fHeld=false,fClaimed=false;
};

}
#endif
