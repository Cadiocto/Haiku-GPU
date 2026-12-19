// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PINNED_RCS_MEMORY_H
#define RENKU_RUN002_PINNED_RCS_MEMORY_H
#include "PinnedCopyMemory.h"
#include "rcs/RcsStage.h"
namespace n150_copy {

// Real native pinned staging of the RCS datapath's disjoint private PPGTT.
// No public DMA address/command hook. There is deliberately no RCS
// publication path until actual render context, CSB and retirement qualify.
class PinnedRcsMemory {
public:
	PinnedRcsMemory() = default;
	PinnedRcsMemory(const PinnedRcsMemory&) = delete;
	PinnedRcsMemory& operator=(const PinnedRcsMemory&) = delete;
	int32_t stage(DmaOwner,const CopyMemoryPolicy&,unsigned pat,unsigned variant,
		uint32_t sequence,uint32_t nonce);
	int32_t clear(); // unsubmitted memory only; retry preserves ownership record
	bool staged() const { return fStaged; }
private:
	int32_t fArea = -1;
	DmaOwner fOwner{};
	bool fStaged = false;
};

} // namespace n150_copy
#endif
