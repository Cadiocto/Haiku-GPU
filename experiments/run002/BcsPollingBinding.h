// SPDX-License-Identifier: MIT
// Gen12LP register usage cross-checked against Linux i915 v6.6 and the
// N100 BcsEngine at 9fc9d65; deliberately no interrupts, reset or mode writes.
#ifndef RENKU_RUN002_BCS_POLLING_BINDING_H
#define RENKU_RUN002_BCS_POLLING_BINDING_H
#include "BcsCsb.h"

namespace n150_copy {
struct BcsPollingIo {
	void* cookie;
	// Must assert exclusive idle execlists mode (not just one ring bit),
	// kept forcewake, correct BCS0 instance, no pending CSB or faults.
	bool (*safeIdle)(void*);
	bool (*read)(void*,uint32_t,uint32_t&);
	bool (*write)(void*,uint32_t,uint32_t);
};

class BcsPollingBinding {
public:
	explicit BcsPollingBinding(BcsPollingIo io) : fIo(io) {}
	BcsPollingBinding(const BcsPollingBinding&)=delete;
	BcsPollingBinding& operator=(const BcsPollingBinding&)=delete;
	// The optional seed must come from the stopped platform owner.
	bool bind(uint64_t hwspGgtt,uint32_t seed=UINT32_MAX,uint32_t entry=UINT32_MAX);
	bool restore(); // exceptional teardown still requires real idle/coherency proof
	uint32_t savedHws() const { return fOldHws; }
	uint32_t savedCursor() const { return fOldCursor; }
	bool installed() const { return fInstalled; }
	bool retained() const { return fHwsAttempted || fCursorAttempted; }
private:
	bool read(uint32_t,uint32_t&);
	bool writeAndCheck(uint32_t,uint32_t,uint32_t,uint32_t);
	const BcsPollingIo fIo;
	uint32_t fOldHws=0,fOldCursor=0;
	bool fHwsAttempted=false,fCursorAttempted=false,fInstalled=false,fResident=false;
};
}
#endif
