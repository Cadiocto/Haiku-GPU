// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PINNED_RCS_MEMORY_H
#define RENKU_RUN002_PINNED_RCS_MEMORY_H
#include "PinnedCopyMemory.h"
#include "rcs/RcsContext.h"
namespace n150_copy {

// Use independent nonblocking guards for the pinned client and the GGTT
// provider. In particular a write callback can run before install returns
// its generation. It must not be able to clear the client's DMA backing.
namespace rcs_detail {
struct Transaction {
	explicit Transaction(bool& flag)
		: busy(flag),acquired(!__atomic_test_and_set(&flag,__ATOMIC_ACQUIRE)) {}
	~Transaction() { if (acquired) __atomic_clear(&busy,__ATOMIC_RELEASE); }
	Transaction(const Transaction&)=delete;
	Transaction& operator=(const Transaction&)=delete;
	bool& busy;
	const bool acquired;
};
}

// Real native pinned staging of the RCS datapath's disjoint private PPGTT.
// No public DMA address/command hook. Only a resident RcsExeclist can
// publish a native fixed draw. No such platform is registered by Live.
struct RcsNativeView {
	uint64_t root,batchVa,contextGgtt;
};
using RcsPageSync=bool (*)(const DmaPage*,size_t);
struct RcsGgttLease {
	void* cookie;
	// Publish only tracked ring/context PTEs, not an engine descriptor.
	// A refused install issues no generation. A partial install MUST
	// return a generation even on failure. Only its client can revoke it.
	bool (*install)(void*,GgttSpan,GgttSpan,const DmaPage (&)[kRcsGlobalPages],uint64_t&);
	bool (*live)(void*,uint64_t);
	bool (*revoke)(void*,uint64_t);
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
class RcsEngineOwner;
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
		RcsVertexSource,RcsBoTicket,void* retained=nullptr);
	bool stageContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,
		RcsGgttLease,RcsPageSync);
	// Call arm or armBound only immediately before a potentially publishing
	// register store. A failed arm exposes no address. A lost result after
	// arm is quarantined, never treated as an unsubmitted job.
	bool arm(RcsNativeView&,RcsPageSync);
	bool armBound(RcsBoTicket,RcsNativeView&,RcsPageSync);
#ifdef __HAIKU__
private:
	// Native callers cannot provide their own idle/ordering booleans.
#endif
	RcsCheck retireBound(RcsBoTicket,bool switchedAwayAndIdle,bool orderedGpuWriteback,RcsPageSync);
	RcsCheck retire(bool switchedAwayAndIdle,bool orderedGpuWriteback,RcsPageSync);
public:
	// Kernel-only readback to a distinct owner buffer. False leaves the
	// buffer unchanged. The successful retirement sync provider must stay
	// resident until clear returns OK.
	bool readBound(RcsBoTicket,uint32_t (&bgra)[1024]);
	int32_t clear(); // only pre-publication or after verified retirement
	// A busy transaction cannot provide a stable staged snapshot.
	bool staged() const;
private:
	friend class RcsExeclist;
	friend class RcsEngineOwner;
	bool readChecked(RcsBoTicket,uint32_t (&out)[1024],RcsEngineOwner* owner);
	mutable bool fBusy=false;
	int32_t stageImage(DmaOwner,const CopyMemoryPolicy&,unsigned,unsigned,uint32_t,uint32_t,void* retained=nullptr);
	int32_t clearImage();
	bool matches(RcsBoTicket) const;
	bool leasesHeld() const;
	RcsCheck refresh(RcsPageSync);
	bool recheck();
	bool armImage(RcsNativeView&,RcsPageSync);
	RcsCheck retireImage(bool,bool,RcsPageSync);
	RcsBoTicket fBound{};
	RcsPageSync fRetireSync=nullptr;
	RcsCheck fResult=RcsCheck::Pending;
	uint32_t fLastBoundSequence=0;
	int32_t fArea = -1;
	DmaOwner fOwner{};
	DmaPage fPages[kRcsVmPages]{};
	DmaPage fGlobals[kRcsGlobalPages]{};
	RcsGgttLease fGgtt{};
	uint64_t fGeneration=0;
	RcsContextProfile fProfile{};
	GgttSpan fRing{},fContext{};
	unsigned fPat=0,fVariant=0;
	uint32_t fSequence=0,fNonce=0;
	bool fStaged=false,fContextReady=false,fPublished=false,fRetired=false,fLost=false;
	// CPU-only snapshot protected by fBusy. Keep the owner off the
	// kernel stack. This storage is never mapped into a GPU address space.
	uint32_t fReadback[kGpuPage/sizeof(uint32_t)]{};
};

// Kernel-only bridge for ONE fixed triangle. The transport must be a resident
// owner. No userspace callback, raw command or address is accepted. A gate
// spans BCS exclusion, DMA acquisition, publication and teardown, in order.
// No device transport is registered by the Live driver until qualified.
struct RcsDispatch {
	RcsBoTicket ticket;
	RcsNativeView view;
	uint64_t epoch;
	unsigned variant;
};

struct RcsObservation {
	RcsDispatch completed;
	bool switchedAwayAndIdle, orderedWriteback;
};

enum class RcsPoll { Pending, Completed, Lost };
struct RcsTransport {
	void* cookie;
	// Zero means contention, with no side effects. Generations never repeat.
	uint64_t (*acquire)(void*);
	bool (*exclusive)(void*,uint64_t);
	// Check the gate at the publication point. Failure may follow a store.
	bool (*publish)(void*,const RcsDispatch&);
	// Independently identify a retired submission from the engine timeline.
	// Keep the record until release, even if visibility is still pending.
	RcsPoll (*observe)(void*,RcsObservation&);
	bool (*release)(void*,uint64_t);
	int64_t (*clock)(void*);
	// Park and cut the hardware reference BEFORE any PTE or pin is removed.
	bool (*detach)(void*,uint64_t)=nullptr;
	bool (*confirm)(void*,uint64_t)=nullptr;
	// Bind the separate engine status page after all PTEs are installed.
	// An unsuccessful attempt still requires detach before any PTE removal.
	bool (*bindStatus)(void*,uint64_t)=nullptr;
};

struct RcsResources {
	DmaOwner dma;
	CopyMemoryPolicy policy;
	unsigned pat;
	RcsContextProfile profile;
	GgttSpan ring,context;
	RcsGgttLease ggtt;
	RcsPageSync sync;
	// Optional kernel-owned, already pinned CPU mapping. The DMA owner
	// validates every physical page again and retains it past drop().
	void* retained=nullptr;
};

// Allocate off-stack. Keep this object and all providers resident until
// close() succeeds. Quarantine requires separate hardware recovery.
class RcsEngineOwner {
public:
	enum class Result { Idle, Busy, Rejected, Waiting, Verified, Mismatch, Quarantine };
#ifdef __HAIKU__
private:
	// Synthetic event providers are only for the host test harness.
#endif
	Result start(RcsTransport,const RcsResources&,RcsVertexSource,RcsBoTicket,
		unsigned variant,int64_t deadline);
public:
	// Only the Waiting -> Verified transition copies an image to the caller.
	Result poll(uint32_t (&out)[1024]);
	bool close();
private:
	friend class RcsExeclist;
	friend class PinnedRcsMemory;
	bool validWindow();
	bool confirmWindow();
	bool fBusy=false;
	Result fState=Result::Idle;
	RcsTransport fLink{};
	RcsDispatch fRequest{};
	RcsPageSync fSync=nullptr;
	int64_t fLast=0,fDeadline=0;
	uint64_t fLastEpoch=0;
	PinnedRcsMemory fImage;
};

} // namespace n150_copy
#endif
