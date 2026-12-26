// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_REGISTER_LEASE_H
#define RENKU_RUN002_VTD_REGISTER_LEASE_H
#include <stdint.h>
#include "VtdWalk.h"
#include "TransitionClock.h"

namespace n150_copy {
// Register encoding: Intel VT-d architecture, Legacy-mode registers, ch. 11.
// Callbacks must target *only* the dedicated IGD remapper. A verified boot
// owner supplies a long-lived epoch and independently parks the requester
// during transitions (including preservation of any live display traffic).
struct VtdRegisterIo {
	void* cookie=nullptr;
	bool (*held)(void*,uint64_t)=nullptr;
	bool (*parked)(void*,uint64_t)=nullptr;
	uint32_t (*read32)(void*,uint32_t)=nullptr;
	uint64_t (*read64)(void*,uint32_t)=nullptr;
	bool (*write32)(void*,uint32_t,uint32_t)=nullptr;
	bool (*write64)(void*,uint32_t,uint64_t)=nullptr;
	uint64_t (*nowUs)(void*)=nullptr;
	void (*pause)(void*)=nullptr;
};

class VtdRegisterLease {
public:
	enum State { Detached, Armed, Active, Restored, Quarantine };
	explicit VtdRegisterLease(VtdRegisterIo io,TransitionClock* clock=nullptr)
		: fIo(io), fClock(clock ? *clock : fLocal) {}
	VtdRegisterLease(const VtdRegisterLease&)=delete;
	VtdRegisterLease& operator=(const VtdRegisterLease&)=delete;
	State state() const { return fState; }
	uint64_t priorRoot() const { return fState==Armed ? fOldRoot : 0; }
	bool arm(uint64_t,unsigned hostBits,uint16_t domain);
	bool check(uint64_t);
	uint64_t capability() const { return fCap; }
	uint64_t extendedCapability() const { return fEcap; }
	uint8_t supportedWalks() const { return fState==Armed ? vtdWalks(fCap) : 0; }
	uint8_t supportedLargePages() const { return fState==Armed ? vtdLargePageSupport(fCap) : 0; }
	bool snoopControl() const { return fState==Armed && vtdSnoopControl(fEcap); }
	VtdAw selectedWalk() const { return vtdPreferred(supportedWalks()); }
	bool activate(uint64_t root,VtdAw layout=VtdAw::Three);
	bool restore(); // caller proved retirement (or no engine was published)
	bool release(); // after GPU MMIO/forcewake release, never while active
private:
	static constexpr uint32_t kTes=1u<<31,kRtps=1u<<30,kWb=1u<<27;
	static constexpr uint64_t kBusy=UINT64_C(1)<<63;
	bool held() const { return fEpoch && fIo.held(fIo.cookie,fEpoch); }
	bool parked() const { return held() && fIo.parked(fIo.cookie,fEpoch); }
	bool set32(uint32_t,uint32_t,uint32_t,uint64_t);
	bool set64(uint32_t,uint64_t,uint32_t,uint64_t);
	bool quiet(uint32_t,uint64_t);
	bool boundary(uint32_t status,uint64_t expectedRoot);
	bool synchronize(uint32_t status,uint64_t expectedRoot);
	bool root(uint64_t from,uint64_t to);
	bool translation(bool);
	bool startWait();
	bool inTime();
	template<class F> bool wait(const F&);
	bool refuse() { fState=Quarantine; return false; }
	const VtdRegisterIo fIo;
	TransitionClock fLocal{}; // standalone lease without a platform handoff
	TransitionClock& fClock;
	uint64_t fDeadline=0;
	bool fAttempted=false;
	State fState=Detached;
	uint64_t fEpoch=0,fOldRoot=0,fRoot=0,fCap=0,fEcap=0,fLimit=0;
	uint32_t fIotlb=0,fVersion=0;
};
}
#endif
