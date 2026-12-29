// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_EXECLIST_H
#define RENKU_RUN002_RCS_EXECLIST_H
#include "PinnedRcsMemory.h"
namespace n150_copy {

// Private platform binding. The owner pins an exclusive, powered RCS0
// Gen12.0 execlist window (BAR0 + 0x2000, UC) and a SEPARATE engine HWSP.
// No CSB event, register value, GPU address or timestamp comes from a client.
// The page must be mapped and seeded at slot zero before the first store.
// enter/leave span every register transaction including its posting read.
// exclusive checks GT faults, VT-d, firmware exclusion, power, topology,
// current PCI identity, pinned mappings, cache policy and exclusion of BCS.
// park must order GPU writes and acknowledge STOP, retaining this binding.
// unbind proves the old HWSP/ring can no longer be fetched before unpin.
// The caller retains all storage through close, including on quarantine.
struct RcsKernelBinding {
	void* cookie;
	volatile uint32_t* regs;
	const volatile uint64_t* hwsp;
	GgttSpan status;
	uint64_t statusDma;
	uint64_t (*acquire)(void*);
	bool (*exclusive)(void*,uint64_t);
	bool (*enter)(void*,uint64_t);
	bool (*leave)(void*,uint64_t);
	bool (*refreshStatus)(void*,uint64_t);
	bool (*park)(void*,uint64_t);
	bool (*unbind)(void*,uint64_t);
	bool (*release)(void*,uint64_t);
	int64_t (*clock)(void*);
	// Called with the 18 PTEs live, before arm. Own the preparation pin
	// through posting and readback. unbind handles a partial bind as well
	// as rejection before this callback, always under the same epoch.
	bool (*bindStatus)(void*,uint64_t,GgttSpan);
};

// Resident and noncopyable. One draw outstanding, never recycle a hardware
// tag across changes in HWSP. Only replace the binding when idle, after the
// previous epoch completed its entire return. No default platform provider.
class RcsExeclist {
public:
	using Result=RcsEngineOwner::Result;
	Result submit(RcsKernelBinding,const RcsResources&,RcsVertexSource,RcsBoTicket,unsigned,int64_t);
	Result poll(uint32_t (&pixels)[1024]);
	bool close() {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || !fOwner.close()) return false;
		fIo={};
		return true;
	}
private:
#ifdef N150_DESKTOP_IRIS
	friend class NativeRcsIrisQueue;
	class NativeRcsIrisQueue* fIris=nullptr;
#endif
	bool window();
	bool publish(const RcsDispatch&);
	RcsPoll observe(RcsObservation&);
	bool detach(uint64_t);
	bool current() const;
	bool basic() const;
	bool ready(unsigned words) const;
	bool queue(unsigned words) const;
	bool intact() const;
	bool parked() const;
	bool idle(bool complete,bool stop) const;
	RcsPoll status();
	template<class F> bool pin(F check) {
		if (!current() || !fIo.enter(fIo.cookie,fJob.epoch)) return false;
		const bool ok=check();
		return fIo.leave(fIo.cookie,fJob.epoch) && ok && current();
	}
	bool fBusy=false;
	RcsKernelBinding fIo{};
	RcsEngineOwner fOwner;
	RcsDispatch fJob{};
	uint32_t fTag=0;
	uint64_t fEvents[2]{};
	unsigned fSeen=0,fConsumed=0;
	uint32_t fCursor=0,fEndStatus=0;
	bool fIsParked=false,fUnbound=false,fLost=false;
};
}
#endif
