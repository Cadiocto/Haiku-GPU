// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <string.h>
#include "CopyJob.h"
#ifdef N150_DESKTOP_SESSION
#include "DesktopFrames.h"
#endif

namespace n150_copy {
namespace {
class TryLock {
public:
	explicit TryLock(bool& flag)
		: fFlag(flag), fHeld(!__atomic_test_and_set(&flag, __ATOMIC_ACQUIRE)) {}
	~TryLock() { if (fHeld) __atomic_clear(&fFlag, __ATOMIC_RELEASE); }
	explicit operator bool() const { return fHeld; }
private:
	bool& fFlag;
	bool fHeld;
};
}

Preflight CopyJob::preflight(JobProof& out) const
{
	// Every inspection starts with no authorizations or borrowed pointers.
	out = {};
	if (!fPlatform.inspect)
		return Preflight::NoOwner;
	const auto result = fPlatform.inspect(fPlatform.cookie, out);
	if (result != Preflight::Ready)
		return result;
	const auto& lease = out.lease;
	if (lease.vendor != 0x8086 || lease.device != 0x46d4
		|| lease.subsystemVendor != 0x1e50 || lease.subsystemDevice != 0x8039
		|| lease.revision != out.profile.qualifiedRevision)
		return Preflight::UnsupportedDevice;
	if (!lease.cookie || !fPlatform.broker.stillOwned)
		return Preflight::NoOwner;
	if (!fPlatform.dma.hold || !fPlatform.dma.drop || !fPlatform.dma.mapPinnedPage
		|| !fPlatform.dma.stillUsable
		|| !validCopyMemoryPolicy(out.memoryPolicy))
		return Preflight::DmaOwnershipUnverified;
	if (!ggttSpan(out.scanout)) return Preflight::ScanoutUnverified;
	if (!fPlatform.reserveAndStage || !fPlatform.releaseGgtt) return Preflight::GgttUnverified;
	if (!fPlatform.broker.makeVisible) return Preflight::PowerCacheUnverified;
	if (!fPlatform.broker.write32) return Preflight::BcsContextUnverified;
	if (!fPlatform.observe || !fPlatform.broker.nowUs) return Preflight::RetirementUnverified;
	return Preflight::Ready;
}

JobStatus CopyJob::prepare(uint64_t client,Pattern pattern,const JobTrace& observer)
{
	return prepareInternal(client,pattern,nullptr,nullptr,nullptr,observer);
}

bool CopyJob::beginSeries(unsigned count,bool renewable)
{
	TryLock lock(fLock);
	if (!lock || !count || count>kBcsMaxTag || fTicket.generation || fLimit
		|| fMemory.area>=0 || fClient || fGgtt || !fPlatform.parkRetired
		|| !fPlatform.retainRetired || !fPlatform.rearm || !fPlatform.syncCpu
		|| (renewable && (count!=kBcsMaxTag || !fPlatform.proveDrained || !fPlatform.issue)))
		return false;
	fLimit=count;
	fRenewable=renewable;
	return true;
}

// Recheck the *previous* ticket against fresh coherent memory before
// overwriting it, even when the last user has already closed the file.
bool CopyJob::retainedReceipt()
{
	if (!fHeld || !fHaveProof || !fSafeRetired || !fEverPublished || !fGgtt
		|| fReturnLost || !fMemory.hasBlt || !fMemory.fRetired
		|| !fPlatform.dma.stillUsable(fPlatform.dma.cookie)
		|| !fPlatform.syncCpu(fPlatform.cookie,fMemory,true)) return false;
	const auto* h=reinterpret_cast<const volatile uint32_t*>(fMemory.global[1].cpu);
	const auto* e=reinterpret_cast<const volatile uint32_t*>(fMemory.global[2].cpu);
	const Completion done{fTicket.sequence,h[0x100/4],e[0],e[1],true,true};
	return done.sequence==fTicket.sequence && done.nonce==fNonce && done.complement==~fNonce
		&& fCsb.observe(fMemory.global[1].cpu,fTicket)==BcsCsb::Result::SwitchedAway
		&& !memcmp(fMemory.cpu,fPageTables,sizeof(fPageTables))
		&& checkPinnedBlt(fMemory,done).result==Result::Passed
		&& fPlatform.dma.stillUsable(fPlatform.dma.cookie);
}

JobStatus CopyJob::prepareBlt(uint64_t client,const BltRequest& request,
	const void* source,void* destination,const JobTrace& observer)
{
	if (!validBltRequest(request) || !destination
		|| (request.operation==uint32_t(BltOperation::Copy) && !source)
		|| (request.operation==uint32_t(BltOperation::Fill) && source))
		return JobStatus::Blocked;
	return prepareInternal(client,{},&request,source,destination,observer);
}

JobStatus CopyJob::prepareBlt(uint64_t client,const BltBatch& batch,
	const void* source,void* destination,const JobTrace& observer)
{
	if (!validBltRequest(batch) || !destination || needsSource(batch)!=(source!=nullptr))
		return JobStatus::Blocked;
	return prepareInternal(client,{},batch.jobs,source,destination,observer,&batch);
}
#ifdef N150_DESKTOP_SESSION
JobStatus CopyJob::prepareBlt(uint64_t client,const FrameList& batch,
	const void* source,void* destination,const JobTrace& observer)
{
	if (!source || !destination) return JobStatus::Blocked;
	return prepareInternal(client,{},nullptr,source,destination,observer,nullptr,&batch);
}
#endif

JobStatus CopyJob::prepareInternal(uint64_t client,Pattern pattern,
	const BltRequest* blt,const void* source,void* destination,const JobTrace& observer,
	const BltBatch* batch,const FrameList* frame)
{
	TryLock lock(fLock);
	if (!lock) return JobStatus::Busy;
	if (fLifetime.state() == BcsLifetime::Quarantined) return JobStatus::Quarantine;
	if (!client || fClient || (!fHeld && (fMemory.area>=0 || fMemory.owner.drop || fGgtt))
		|| fLifetime.state()!=BcsLifetime::Idle) return JobStatus::Busy;
	if (fReturnLost) return JobStatus::Quarantine;
	const bool rollover=fRenewable && fTicket.tag==kBcsMaxTag;
	const bool render=blt || frame;
	if (fLimit && (!render || (fTicket.tag>=fLimit && !rollover)
		|| (fTicket.tag && !fHeld) || fTicket.sequence==UINT32_MAX))
		return JobStatus::Exhausted;
	const bool reuse=fHeld;
	if (!reuse) fHaveProof=false;
	if (reuse && !retainedReceipt()) {
		fReturnLost=true;
		return JobStatus::Quarantine;
	}
	const auto deny=[&](JobRefusal kind,const char* why) {
		observer.fail(kind,why,B_NOT_ALLOWED);
		return JobStatus::Blocked;
	};
	JobProof next{};
	const auto checked=preflight(next);
	if (observer.preflightResult) observer.preflightResult(observer.cookie,checked);
	if (checked!=Preflight::Ready) return JobStatus::Blocked;
	const auto& p = next;
	if (blt) {
		if (!validBltRequest(*blt) || !destination
			|| (blt->operation==uint32_t(BltOperation::Copy) && !source))
			return deny(JobRefusal::Profile,"blt_request");
		if ((batch || blt->operation==uint32_t(BltOperation::Fill)) && !p.nativeColorFill)
			return deny(JobRefusal::Profile,"native_color_fill");
	} else if (frame) {
#ifdef N150_DESKTOP_SESSION
		if (!fRenewable || !reuse || !fMemory.frames || !source || !destination
			|| source!=fMemory.frames->spare() || destination!=fMemory.frames->reference()
			|| !p.nativeColorFill || !packFrame(*frame,fPackets))
			return deny(JobRefusal::Profile,"frame_request");
#else
		return deny(JobRefusal::Profile,"no_frames");
#endif
	} else {
		if ((pattern.paired && (pattern.solid || !pattern.nativeSolid))
			|| (pattern.nativeSolid && !pattern.solid && !pattern.paired))
			return deny(JobRefusal::Profile,"pair_shape");
		if (pattern.nativeSolid && !p.nativeColorFill)
			return deny(JobRefusal::Profile,"native_color_fill");
		pattern.nativeSolid=(pattern.solid || pattern.paired) && p.nativeColorFill;
	}
	if (!planGgtt(p.allowed,p.scanout,p.occupied,p.occupiedCount,p.clear,p.clearCount,fPlan))
		return deny(JobRefusal::Window,"plan_ggtt");
	// The cold broker compares this independently recomputed plan and
	// epoch to the sole claimed window before allocating or mapping.
	// In the Live route clear[] contains just the seven authorized VAs.
	// A changed assignment fails the kernel ticket/plan comparison.
	if (!fPlatform.broker.stillOwned(fPlatform.broker.cookie,p.lease,p.profile,fPlan))
		return deny(JobRefusal::Lease,"broker_ownership");
	if (reuse) {
		if (fProof.lease.cookie!=p.lease.cookie || fProof.pat!=p.pat
			|| fProof.scanout.offset!=p.scanout.offset || fProof.scanout.bytes!=p.scanout.bytes
			|| !retainedReceipt()
			// Keep the old ticket and coherent pages intact until both
			// sides of the transfer have checked them. A failed transfer
			// cannot be retried by another client or by close().
			|| (rollover && (!fLifetime.renewTags(fPlatform.cookie,fPlatform.proveDrained)
				|| !retainedReceipt()))
			|| !fPlatform.rearm(fPlatform.cookie,p.lease.cookie,fTicket.tag)
			|| (rollover && !retainedReceipt())) {
			observer.fail(JobRefusal::Lease,rollover ? "series_drain":"series_rearm",B_NOT_ALLOWED);
			fReturnLost=true;
			return JobStatus::Quarantine;
		}
		fHeld=false;
		fMemory.fMayBePublished=fMemory.fRetired=false;
		fMemory.stagedNonce=0;
	}
	fHaveProof=false;
	fProof=next;
	if (fLifetime.prepareChecked(fTicket) != BcsLifetime::PrepareStatus::Ready) {
		observer.fail(JobRefusal::Lease,"ticket_exhausted",B_BUSY);
		return JobStatus::Exhausted;
	}
	fClient = client;
	fEverPublished = fSafeRetired = false;
	fReceiptIssue=ReceiptIssue::None;
	fNonce = BcsLifetime::nonceFor(fTicket.sequence);
	const auto fail = [&](const char* where,int32_t status=B_BAD_DATA) {
		observer.fail(JobRefusal::Stage,where,status);
		fLifetime.cancelBeforePublish(fTicket);
		fClient = 0;
		return cleanup() == JobStatus::Ready ? JobStatus::StageFailed : JobStatus::CleanupPending;
	};
	if (fNonce == kPoison || ~fNonce == kPoison) return fail("nonce_collision");
	const auto allocation=reuse ? B_OK:allocatePinnedCopy(fMemory,fPlatform.dma,p.pat,p.memoryPolicy,
		true,observer);
	if (allocation!=B_OK) return fail("allocate_pinned",allocation);
	if (fLimit && !reuse) memcpy(fPageTables,fMemory.cpu,sizeof(fPageTables));
#ifdef N150_DESKTOP_SESSION
	const bool previousFrame=fMemory.frameJob;
	fMemory.frameJob=frame!=nullptr;
	if (frame) {
		if (!fMemory.frames->stage(*frame,source,previousFrame)) return fail("frame_pixels");
		fMemory.hasBlt=true;
		fMemory.stagedNonce=fNonce;
		fMemory.stagedPattern={};
	} else
#endif
	{
		const bool staged=batch ? stagePinnedBatch(fMemory,fNonce,*batch,source,destination) : blt
			? stagePinnedBlt(fMemory,fNonce,*blt,source,destination)
			: stagePinnedCopy(fMemory,fNonce,pattern);
		if (!staged) return fail("stage_pixels");
	}

	auto* ring = reinterpret_cast<uint32_t*>(fMemory.global[0].cpu);
	auto* hwsp = reinterpret_cast<uint32_t*>(fMemory.global[1].cpu);
	auto* evidence = reinterpret_cast<uint32_t*>(fMemory.global[2].cpu);
	hwsp[0x100/4] = kPoison;
	evidence[0] = evidence[1] = kPoison;
	const RingInput in{fPlan.ring.offset,fPlan.hwsp.offset,fPlan.evidence.offset,
		fPlan.context.offset,fTicket.sequence,fNonce};
	RingTails tails{};
	uint64_t root=fMemory.root;
#ifdef N150_DESKTOP_SESSION
	if (frame) root=fMemory.frames->pool.tables.device.start;
#endif
	const bool packed=
#ifdef N150_DESKTOP_SESSION
		frame ? desktopRing(in,ring,tails,fPackets) :
#endif
		batch ? packBcsRing(in,ring,kGpuPage/4,tails,*batch) : blt
		? packBcsRing(in,ring,kGpuPage/4,tails,*blt)
		: packBcsRing(in,ring,kGpuPage/4,tails,pattern);
	if (!fCsb.arm(fMemory.global[1].cpu,fTicket)) return fail("csb_arm");
	if (!packed) return fail("ring_pack");
	if (!fPlatform.dma.stillUsable(fPlatform.dma.cookie)) return fail("dma_before_stage");
	if (fPlatform.syncCpu && !fPlatform.syncCpu(fPlatform.cookie,fMemory,true))
		return fail("cpu_sync");
	fGgtt = true;
	if (!fPlatform.reserveAndStage(fPlatform.cookie,p,fPlan,fMemory.global,root,tails))
		return fail("reserve_stage");
	if (!fPlatform.dma.stillUsable(fPlatform.dma.cookie)) return fail("dma_after_stage");
	if (fRenewable && !fPlatform.issue(fPlatform.cookie,p.lease.cookie,fPlan.context.offset,fTicket))
		return fail("series_grant");
	fHasBlt=render;
	fBltDestination=render ? destination : nullptr;
	fBltDestinationBytes=blt ? blt->destinationBytes : 0;
#ifdef N150_DESKTOP_SESSION
	if (frame) fBltDestinationBytes=kFrameBytes;
#endif
	return JobStatus::Ready;
}

JobStatus CopyJob::submit(uint64_t client, uint64_t deadlineUs,const JobObserver& observer)
{
	TryLock lock(fLock);
	if (!lock) return JobStatus::Busy;
	if (fLifetime.state() == BcsLifetime::Quarantined) return JobStatus::Quarantine;
	if (!client || client != fClient || fLifetime.state() != BcsLifetime::Prepared) {
		observer.fail(JobRefusal::Submit,"submit_client",B_NOT_ALLOWED);
		return JobStatus::Blocked;
	}
	fSubmitClock = fPlatform.broker.nowUs(fPlatform.broker.cookie);
	recordClock(fSubmitClock);
	fDeadline = deadlineUs;
	fMemory.fMayBePublished = true;
	// Couple the held memory epoch to each ownership check in dispatch,
	// including the checks before and after the LOAD write.
	const BcsBroker guarded{this,
		[](void* opaque) {
			const auto& p = static_cast<CopyJob*>(opaque)->fPlatform;
			return p.broker.nowUs(p.broker.cookie);
		},
		[](void* opaque,const BcsLease& lease,const BcsProfile& profile,const GgttPlan& plan) {
			const auto& p = static_cast<CopyJob*>(opaque)->fPlatform;
			return p.dma.stillUsable(p.dma.cookie)
				&& p.broker.stillOwned(p.broker.cookie,lease,profile,plan);
		},
		[](void* opaque) {
			const auto& p = static_cast<CopyJob*>(opaque)->fPlatform;
			const auto& job=*static_cast<CopyJob*>(opaque);
			const auto& m=job.fMemory;
			const auto* hwsp=reinterpret_cast<const volatile uint32_t*>(m.global[1].cpu);
			const auto* evidence=reinterpret_cast<const volatile uint32_t*>(m.global[2].cpu);
			return (!p.syncCpu || p.syncCpu(p.cookie,job.fMemory,true))
				&& p.broker.makeVisible(p.broker.cookie)
				&& stagedCopyIntact(m) && job.fCsb.pristine(m.global[1].cpu,job.fTicket)
				&& !hwsp[kBcsPreemptOffset/4] && hwsp[0x100/4]==kPoison
				&& evidence[0]==kPoison && evidence[1]==kPoison;
		},
		[](void* opaque,uint32_t reg,uint32_t data) {
			const auto& p = static_cast<CopyJob*>(opaque)->fPlatform;
			return p.broker.write32(p.broker.cookie,reg,data);
		},[](void* opaque) {
			auto& job=*static_cast<CopyJob*>(opaque);
			const auto& p=job.fPlatform;
			return p.broker.withdraw && p.dma.stillUsable(p.dma.cookie)
				&& p.broker.withdraw(p.broker.cookie);
		}};
	const auto r = dispatchBcs(fLifetime,fTicket,fProof.lease,fProof.profile,
		fPlan,guarded,deadlineUs,fLastClock);
	if (r.state == BcsDispatchState::Published) {
		// Include the final dispatch ownership check in the polling timeline.
		recordClock(r.lastClockUs);
		fEverPublished = true;
		return JobStatus::Submitted;
	}
	if (r.state == BcsDispatchState::Quarantined) {
		// LOAD publication may have occurred, but dispatch did not prove it.
		// Keep custody and report uncertainty without setting a submitted bit.
		fEverPublished = true;
		// Once publication is uncertain, caller-owned surfaces are no longer
		// referenced. The private DMA backing remains quarantined in this job.
		fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
		return JobStatus::PublicationUncertain;
	}
	observer.fail(JobRefusal::Submit,"dispatch_refused",B_NOT_ALLOWED);
	// Withdrawn consumed the ticket, but has not released any resources.
	if (r.state!=BcsDispatchState::Withdrawn && !fLifetime.cancelBeforePublish(fTicket))
		return quarantine();
	fMemory.fMayBePublished = false;
	fClient = 0;
	// No ring publication occurred. The caller may close/free its surface
	// even when private DMA/GGTT cleanup must remain pending.
	fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
	return cleanup() == JobStatus::Ready ? JobStatus::Cancelled : JobStatus::CleanupPending;
}

JobStatus CopyJob::quarantine()
{
	fLifetime.timeout(fTicket);
	fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
	return JobStatus::Quarantine;
}

JobStatus CopyJob::poll(Check& out,const uint64_t* entryClock)
{
	TryLock lock(fLock);
	if (!lock) {
		// A refused attempt must not lose a sample older than the last
		// completed queue observation. Only the lock holder mutates the job.
		if (entryClock && *entryClock<__atomic_load_n(&fLastClock,__ATOMIC_ACQUIRE))
			return JobStatus::Quarantine;
		return JobStatus::Busy;
	}
	if (fLifetime.state() == BcsLifetime::Quarantined) return JobStatus::Quarantine;
	if (fLifetime.state() != BcsLifetime::Published) return JobStatus::Blocked;
	const auto now = fPlatform.broker.nowUs(fPlatform.broker.cookie);
	// Include the caller's first observed poll time in the monotonic chain.
	// An expired sample cannot be made timely by a later clock rollback.
	if ((entryClock && (*entryClock < fLastClock || *entryClock > now
		|| *entryClock >= fDeadline)) || now < fLastClock || now >= fDeadline
		|| !fPlatform.dma.stillUsable(fPlatform.dma.cookie)) return quarantine();
	const auto r = fPlatform.observe(fPlatform.cookie,fProof,fPlan,fTicket);
	const bool dmaStillUsable = fPlatform.dma.stillUsable(fPlatform.dma.cookie);
	const auto after = fPlatform.broker.nowUs(fPlatform.broker.cookie);
	if (after < now || after >= fDeadline || !r.ownerStillHeld
		|| !r.noFault || !r.scanoutUnchanged || !dmaStillUsable)
		return quarantine();
	recordClock(after);
	if (!r.cpuVisible) return JobStatus::Pending;
	if (fPlatform.syncCpu && !fPlatform.syncCpu(fPlatform.cookie,fMemory,false))
		return quarantine();
	fReceiptIssue=ReceiptIssue::Csb;
	const auto csb=fCsb.observe(fMemory.global[1].cpu,fTicket);
	if (csb==BcsCsb::Result::Unsafe) return quarantine();
	const auto pending=[&]() {
		const auto sampled=fPlatform.broker.nowUs(fPlatform.broker.cookie);
		if (sampled<fLastClock || sampled>=fDeadline) return quarantine();
		recordClock(sampled);
		return JobStatus::Pending;
	};
	if (csb!=BcsCsb::Result::SwitchedAway || !r.engineIdle
		|| !r.switchedAway || !r.completedContext) return pending();
	const auto* hwsp = reinterpret_cast<const volatile uint32_t*>(fMemory.global[1].cpu);
	const auto* evidence = reinterpret_cast<const volatile uint32_t*>(fMemory.global[2].cpu);
	fReceiptIssue=ReceiptIssue::Data;
	const Completion c{fTicket.sequence,hwsp[0x100/4],evidence[0],evidence[1],true,true};
	if (c.sequence != fTicket.sequence || c.nonce != fNonce || c.complement != ~fNonce)
		return pending();
	const bool paired=fMemory.stagedPattern.paired;
	const auto inspectPixels=[&]() {
		return fHasBlt ? checkPinnedBlt(fMemory,c) : checkPinnedCopy(fMemory,c);
	};
	fReceiptIssue=ReceiptIssue::None;
	const Check verify=inspectPixels();
	if (!fPlatform.dma.stillUsable(fPlatform.dma.cookie)) return quarantine();
	const auto ended=fPlatform.broker.nowUs(fPlatform.broker.cookie);
	if (ended < fLastClock || ended >= fDeadline
		|| fCsb.observe(fMemory.global[1].cpu,fTicket)!=BcsCsb::Result::SwitchedAway)
		return quarantine();
	if (fPlatform.noteRetirement && !fPlatform.noteRetirement(fPlatform.cookie,fProof.lease.cookie))
		return quarantine();
	// A changed result or receipt during the scanout walk contradicts
	// the idle proof. Never return pixels checked only before that walk.
	if (!fPlatform.dma.stillUsable(fPlatform.dma.cookie)) return quarantine();
	const auto confirmed=inspectPixels();
	if (confirmed.result!=verify.result || confirmed.fillResult!=verify.fillResult
		|| confirmed.mismatches!=verify.mismatches || confirmed.firstMismatch!=verify.firstMismatch
		|| hwsp[0x100/4]!=c.sequence || evidence[0]!=c.nonce || evidence[1]!=c.complement
		|| fCsb.observe(fMemory.global[1].cpu,fTicket)!=BcsCsb::Result::SwitchedAway)
		return quarantine();
	// noteRetirement includes the scanout comparison and the guarded
	// engine/PTE proof. A late observation cannot authorize cleanup.
	const auto proved=fPlatform.broker.nowUs(fPlatform.broker.cookie);
	// A clock frozen across the whole dispatch and verification gives
	// no evidence that the deadline has been respected.
	if (proved<ended || proved<=fSubmitClock || proved>=fDeadline) return quarantine();
	if (fPlatform.confirmRetirement && !fPlatform.confirmRetirement(fPlatform.cookie))
		return quarantine();
	out = verify;
	if (!fLifetime.retire(fTicket,true,true,true,true)) return quarantine();
	// Only successful retirement turns the last observation into a
	// receipt. The queue is serialized and cannot poll a retired ticket.
	recordClock(proved);
	fHaveProof=true;
	fSafeRetired = fMemory.fRetired = true;
	const bool keep=fLimit && (fTicket.tag<fLimit || fRenewable)
		&& fTicket.sequence!=UINT32_MAX && fHasBlt && fBltDestination
		&& verify.result==Result::Passed;
	if (fPlatform.parkRetired) {
		// The receipt authorizes a stop, never release by itself. After
		// STOP, reread the coherent CSB, nonce and both checked surfaces.
		// A refused stop cannot be retried by close() or retryCleanup().
		const auto freeze=[&]() {
			if (!(keep ? fPlatform.retainRetired(fPlatform.cookie,fProof.lease.cookie,fTicket.tag)
					: fPlatform.parkRetired(fPlatform.cookie,fProof.lease.cookie))
				|| !fPlatform.dma.stillUsable(fPlatform.dma.cookie)
				|| (fPlatform.syncCpu && !fPlatform.syncCpu(fPlatform.cookie,fMemory,false)))
				return false;
			const auto stable=inspectPixels();
			return stable.result==verify.result && stable.fillResult==verify.fillResult
				&& stable.mismatches==verify.mismatches && stable.firstMismatch==verify.firstMismatch
				&& hwsp[0x100/4]==c.sequence && evidence[0]==c.nonce
				&& evidence[1]==c.complement
				&& fCsb.observe(fMemory.global[1].cpu,fTicket)==BcsCsb::Result::SwitchedAway
				&& fPlatform.dma.stillUsable(fPlatform.dma.cookie);
		};
		if (!freeze()) {
			fReturnLost=true;
			fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
			fClient=0;
			return JobStatus::CleanupPending;
		}
	}
	if (fHasBlt && verify.result==Result::Passed && fBltDestination) {
#ifdef N150_DESKTOP_SESSION
		if (fMemory.frameJob) {
			if (!fMemory.frames || fBltDestinationBytes!=kFrameBytes
				|| !fMemory.frames->capture(fBltDestination)) {
				fReturnLost=true;
				fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
				fClient=0;
				return JobStatus::CleanupPending;
			}
		} else
#endif
		if (fBltDestinationBytes==kBacking)
			memcpy(fBltDestination,fMemory.privatePages[kDestinationPage].cpu,kBacking);
	}
	fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
	fClient = 0;
	if (keep) {
		fHeld=true;
		if (!retainedReceipt()) {
			fReturnLost=true;
			return JobStatus::Quarantine;
		}
		return JobStatus::Verified;
	}
	if (cleanup() != JobStatus::Ready) return JobStatus::CleanupPending;
	return out.result == Result::Passed
		&& (!paired || out.fillResult==Result::Passed)
		? JobStatus::Verified : JobStatus::Mismatch;
}

JobStatus CopyJob::cleanup()
{
	if (fReturnLost || fLifetime.state() == BcsLifetime::Quarantined || (fEverPublished && !fSafeRetired))
		return JobStatus::Quarantine;
	if (fHeld) {
		if (!retainedReceipt() || !fPlatform.parkRetired(fPlatform.cookie,fProof.lease.cookie)
			|| !retainedReceipt()) {
			fReturnLost=true;
			return JobStatus::CleanupPending;
		}
		fHeld=false;
	}
	if (fGgtt) {
		if (!fPlatform.releaseGgtt(fPlatform.cookie)) {
			// A partial detach after a managed LOAD must never be treated
			// as fresh authority by owner.close(). Keep cold pre-LOAD
			// rollback and independent unmap retries available.
			if (fSafeRetired && fPlatform.parkRetired) fReturnLost=true;
			return JobStatus::CleanupPending;
		}
		fGgtt = false;
	}
	const auto result = fEverPublished ? releaseRetiredCopy(fMemory)
		: releaseUnpublishedCopy(fMemory);
	if (result != B_OK) return JobStatus::CleanupPending;
	fEverPublished = fSafeRetired = false;
	fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
	return JobStatus::Ready;
}

JobStatus CopyJob::close(uint64_t client)
{
	TryLock lock(fLock);
	if (!lock) return JobStatus::Busy;
	if (!client || client != fClient) return JobStatus::Blocked;
	fClient = 0;
	if (fLifetime.state() == BcsLifetime::Quarantined) return JobStatus::Quarantine;
	if (fLifetime.state() == BcsLifetime::Published) {
		// Continue verifying the private BLT, but the client can free its
		// external surface as soon as close returns.
		fBltDestination=nullptr; fBltDestinationBytes=0;
		return JobStatus::Pending;
	}
	if (!fLifetime.cancelBeforePublish(fTicket)) return JobStatus::Blocked;
	// close() cancels a prepared but unpublished request, so the external
	// surface lifetime ends independently from private DMA resource cleanup.
	fHasBlt=false; fBltDestination=nullptr; fBltDestinationBytes=0;
	return cleanup() == JobStatus::Ready ? JobStatus::Cancelled : JobStatus::CleanupPending;
}

JobStatus CopyJob::retryCleanup()
{
	TryLock lock(fLock);
	if (!lock) return JobStatus::Busy;
	if (fLifetime.state() != BcsLifetime::Idle)
		return fLifetime.state() == BcsLifetime::Quarantined ? JobStatus::Quarantine : JobStatus::Busy;
	return cleanup();
}

JobStatus CopyJob::renew()
{
	TryLock lock(fLock);
	if (!lock || fGgtt || fMemory.area >= 0 || fMemory.owner.drop || fClient)
		return JobStatus::Busy;
	// Explicitly bounded series have surrendered their mappings. Only
	// the retained owner handoff inside prepareInternal can renew a series.
	if (fLimit) return JobStatus::Exhausted;
	return fLifetime.renewTags(fPlatform.cookie,fPlatform.proveDrained)
		? JobStatus::Ready : JobStatus::Exhausted;
}
}
