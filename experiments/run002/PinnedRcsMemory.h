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

// A trusted producer adapter, never a pointer obtained from userspace.
struct RcsVertexSource {
	void* cookie;
	bool (*capture)(void*,uint64_t handle,uint64_t serial,uint32_t offset,uint32_t (&)[12]);
};

// A private owner allocates strictly increasing sequences per retained
// context and chooses nonces. The client can select no DMA address or code.
struct RcsBoTicket {
	uint64_t handle,serial;
	uint32_t offset,sequence,nonce;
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
	// Snapshot exactly one live generation into a private, read-only vertex
	// leaf. Caller retains the producer open only for this synchronous copy.
	// An independent native ticket authorizes arm and retirement thereafter.
	int32_t stageBound(DmaOwner,const CopyMemoryPolicy&,unsigned pat,unsigned variant,
		RcsVertexSource,RcsBoTicket);
	bool stageContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,
		RcsGgttLease,RcsPageSync);
	// Call arm or armBound only immediately before a potentially publishing
	// register store. A failed arm exposes no address. A lost result after
	// arm is quarantined, never treated as an unsubmitted job.
	bool arm(RcsNativeView&,RcsPageSync);
	bool armBound(RcsBoTicket,RcsNativeView&,RcsPageSync);
	RcsCheck retireBound(RcsBoTicket,bool switchedAwayAndIdle,bool orderedGpuWriteback,RcsPageSync);
	RcsCheck retire(bool switchedAwayAndIdle,bool orderedGpuWriteback,RcsPageSync);
	int32_t clear(); // only pre-publication or after verified retirement
	bool staged() const { return fStaged; }
private:
	bool matches(RcsBoTicket) const;
	bool armImage(RcsNativeView&,RcsPageSync);
	RcsCheck retireImage(bool,bool,RcsPageSync);
	RcsBoTicket fBound{};
	uint32_t fLastBoundSequence=0;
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
