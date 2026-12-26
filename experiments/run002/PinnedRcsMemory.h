// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PINNED_RCS_MEMORY_H
#define RENKU_RUN002_PINNED_RCS_MEMORY_H
#include "PinnedCopyMemory.h"
#include "rcs/RcsContext.h"
namespace n150_copy {

// Real native pinned staging of the RCS datapath's disjoint private PPGTT.
// No public DMA address/command hook. There is deliberately no RCS
// publication path until actual render context, CSB and retirement qualify.
struct RcsNativeView {
	uint64_t root,batchVa,contextGgtt;
};
using RcsPageSync=bool (*)(const DmaPage*,size_t);
struct RcsGgttLease {
	void* cookie;
	// Publish only tracked ring/context PTEs, not an engine descriptor.
	// A failed install must leave enough state for idempotent revoke().
	bool (*install)(void*,GgttSpan,GgttSpan,const DmaPage (&)[kRcsGlobalPages]);
	bool (*live)(void*);
	bool (*revoke)(void*);
};

// The provider owns context switches, TLB and GPU cache retirement. CPU
// cache operations alone never establish safe release or completed pixels.
class PinnedRcsMemory {
public:
	PinnedRcsMemory() = default;
	PinnedRcsMemory(const PinnedRcsMemory&) = delete;
	PinnedRcsMemory& operator=(const PinnedRcsMemory&) = delete;
	int32_t stage(DmaOwner,const CopyMemoryPolicy&,unsigned pat,unsigned variant,
		uint32_t sequence,uint32_t nonce);
	// Call only immediately before a potentially publishing register store;
	// false takes no new reference and exposes no address. A lost result
	// after arm() is quarantined, not treated as an unsubmitted job.
	bool stageContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,
		RcsGgttLease,RcsPageSync);
	bool arm(RcsNativeView&,RcsPageSync);
	RcsCheck retire(bool switchedAwayAndIdle,bool orderedGpuWriteback,RcsPageSync);
	int32_t clear(); // only pre-publication or after verified retirement
	bool staged() const { return fStaged; }
private:
	int32_t fArea = -1;
	DmaOwner fOwner{};
	DmaPage fPages[kRcsVmPages]{};
	DmaPage fGlobals[kRcsGlobalPages]{};
	RcsGgttLease fGgtt{};
	RcsContextProfile fProfile{};
	GgttSpan fRing{},fContext{};
	unsigned fPat=0,fVariant=0;
	uint32_t fSequence=0,fNonce=0;
	bool fStaged=false,fContextReady=false,fPublished=false,fRetired=false,fLost=false;
};

} // namespace n150_copy
#endif
