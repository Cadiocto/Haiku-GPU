// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_COPY_JOB_H
#define RENKU_N150_COPY_JOB_H
#include "BcsDispatch.h"
#include "BcsCsb.h"
#include "PinnedCopyMemory.h"
#ifdef N150_DESKTOP_SESSION
#include "LargeBlt.h"
#endif

namespace n150_copy {
struct FrameList;
enum class Preflight {
	Ready, NoOwner, UnsupportedDevice, DmarUnavailable, DrhdUnresolved,
	TranslationUnverified, DmaOwnershipUnverified, ScanoutUnverified,
	GgttUnverified, BcsContextUnverified, PowerCacheUnverified, RetirementUnverified,
};
enum class JobStatus {
	Ready, Blocked, Busy, Exhausted, StageFailed, Cancelled, Submitted,
	Pending, Verified, Mismatch, Quarantine, CleanupPending,
	PublicationUncertain,
};
struct JobProof {
	BcsLease lease;
	BcsProfile profile;
	GgttSpan allowed, scanout;
	const GgttSpan* occupied;
	size_t occupiedCount;
	const bool* clear;
	size_t clearCount;
	CopyMemoryPolicy memoryPolicy;
	unsigned pat;
	bool nativeColorFill=false; // independently qualified Gen12.0 XY_COLOR_BLT
};
struct Retirement {
	bool ownerStillHeld, switchedAway, engineIdle, noFault, scanoutUnchanged;
	bool completedContext, cpuVisible; // independent owner/CSB and DMA visibility proofs
};
struct JobPlatform {
	void* cookie;
	// Snapshot and referenced arrays must remain valid while held.
	Preflight (*inspect)(void*, JobProof&);
	DmaOwner dma;
	BcsBroker broker;
	// The attempted reservation is recorded even on failure. releaseGgtt
	// must be safe and retryable after a partial reservation or staging failure.
	// No command publication is allowed inside either callback.
	// The provider must program an exclusive cold CSB cursor (0),
	// matching the already initialized private HWSP.
	bool (*reserveAndStage)(void*, const JobProof&, const GgttPlan&,
		const DmaPage (&)[kGlobalPages], uint64_t root, RingTails);
	bool (*releaseGgtt)(void*);
	Retirement (*observe)(void*, const JobProof&, const GgttPlan&,
		const BcsLifetime::Ticket&);
	bool (*proveDrained)(void*, uint64_t);
	bool (*syncCpu)(void*,const PinnedCopyMemory&,bool beforeGpu) = nullptr;
	bool (*noteRetirement)(void*,uint64_t epoch) = nullptr;
	// Invoked exactly once after retirement, with all mappings still live.
	bool (*parkRetired)(void*,uint64_t epoch) = nullptr;
	// Final bounded sample, under the poll pin after the last clock.
	bool (*confirmRetirement)(void*) = nullptr;
	// Managed M2 only. The old receipt is still intact on entry.
	bool (*retainRetired)(void*,uint64_t epoch,uint32_t tag)=nullptr;
	bool (*rearm)(void*,uint64_t epoch,uint32_t tag)=nullptr;
	// Bind this staged ticket to the independently advanced MMIO grant.
	bool (*issue)(void*,uint64_t epoch,uint64_t context,const BcsLifetime::Ticket&)=nullptr;
};

// Optional synchronous callback, never retained in the device queue.
struct JobTrace : JobObserver {
	void (*preflightResult)(void*,Preflight)=nullptr;
};

// One device-owned object, not one object per client. Closing the client
// detaches the handle, never drops published/quarantined pages. A device
// module that has a live or quarantined job may not be unloaded.
class CopyJob {
public:
	// The privileged platform serializes other GGTT users and validates the
	// plan under the same retained device epoch before granting a reservation.
	explicit CopyJob(const JobPlatform& platform) : fPlatform(platform) {}
	JobStatus prepare(uint64_t client, Pattern = {},const JobTrace& = {});
	JobStatus prepareBlt(uint64_t client,const BltRequest&,const void* source,void* destination,
		const JobTrace& = {});
	JobStatus prepareBlt(uint64_t client,const BltBatch&,const void* source,void* destination,
		const JobTrace& = {});
#ifdef N150_DESKTOP_SESSION
	JobStatus prepareBlt(uint64_t client,const FrameList&,const void* source,void* destination,
		const JobTrace& = {});
#endif
	bool beginSeries(unsigned count,bool renewable=false);
	uint32_t currentTag() const { return fTicket.tag; }
	JobStatus submit(uint64_t client, uint64_t deadlineUs,const JobObserver& = {});
	JobStatus poll(Check&,const uint64_t* entryClock=nullptr);
	// Serialized owner only. Zero until the ticket retires. The last proof
	// survives cleanup and is reset before a new preparation.
	enum class ReceiptIssue { None, Csb, Data };
	ReceiptIssue receiptIssue() const { return fReceiptIssue; }
	uint64_t proofClock() const { return fHaveProof ? fLastClock : 0; }
	JobStatus close(uint64_t client);
	JobStatus retryCleanup();
	bool hasBorrowedSurface() const { return fHasBlt && fBltDestination != nullptr; }
	CopyJob(const CopyJob&) = delete;
	CopyJob& operator=(const CopyJob&) = delete;
	JobStatus renew();
	Preflight preflight(JobProof& out) const;
private:
	JobStatus prepareInternal(uint64_t,Pattern,const BltRequest*,const void*,void*,const JobTrace&,
		const BltBatch* batch=nullptr,const FrameList* frame=nullptr);
	JobStatus cleanup();
	JobStatus quarantine();
	void recordClock(uint64_t value) {
		__atomic_store_n(&fLastClock,value,__ATOMIC_RELEASE);
	}
	const JobPlatform fPlatform;
	bool fLock = false;
	unsigned fLimit=0;
	bool fHeld=false, fRenewable=false;
	bool retainedReceipt();
	uint64_t fPageTables[7][512]{}; // private snapshot, never on a kernel stack
	bool fGgtt = false, fEverPublished = false, fSafeRetired = false;
	ReceiptIssue fReceiptIssue=ReceiptIssue::None;
	bool fHasBlt=false, fHaveProof=false, fReturnLost=false;
	void* fBltDestination=nullptr;
	uint32_t fBltDestinationBytes=0, fNonce=0;
	uint64_t fDeadline = 0, fClient = 0, fLastClock = 0;
	uint64_t fSubmitClock=0;
	JobProof fProof{};
	GgttPlan fPlan{};
	BcsLifetime fLifetime;
	BcsCsb fCsb;
	BcsLifetime::Ticket fTicket{};
#ifdef N150_DESKTOP_SESSION
	FramePackets fPackets{};
#endif
	PinnedCopyMemory fMemory;
};
}
#endif
