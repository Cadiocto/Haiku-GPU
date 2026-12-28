// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "PlatformEvidence.h"
#include "NativeCopySession.h"

namespace n150_copy {
NativeCopySession::NativeCopySession(DmaSession dma,NativePowerOwner power,
	NativeHardwareFence platform,KernelBcsContextProfile profile,NativeCopyAuthority authority)
	: fPlatform(platform), fAuthority(authority), fColdMode(profile.coldModeTransitionVerified), fDma(dma), fWake(power),
	  fCache({this,
		[](void* c,uint64_t epoch) { return static_cast<NativeCopySession*>(c)->powered(epoch); },
		[](void* c,uint64_t epoch,const CachePolicyDiagnostic& evidence) {
			static_cast<NativeCopySession*>(c)->fDma.reportCachePolicy(epoch,evidence);
		},
		[](void* c,uint64_t) {
			return static_cast<NativeCopySession*>(c)->fDma.cacheQuiesce();
		},
		[](void* c,uint64_t) {
			return static_cast<NativeCopySession*>(c)->fDma.cacheQuiesced();
		},
		[](void* c,uint64_t) {
			return static_cast<NativeCopySession*>(c)->fDma.cacheResume();
		},{},[](void* c) {
			return static_cast<NativeCopySession*>(c)->fDma.nativeStatus();
		},enter,leave}),
	  fTopology({this,[](void* c,uint64_t epoch) { return static_cast<NativeCopySession*>(c)->powered(epoch); }}),
	  fMmio(makeFence(this)),
	  fController(fDma,fMmio,fCache,profile,authority)
{
}
NativeHardwareFence NativeCopySession::makeFence(NativeCopySession* self)
{
	return {self,
		[](void* c,uint64_t e) { return static_cast<NativeCopySession*>(c)->live(e); },
		[](void* c,uint64_t e) {
			auto& s=*static_cast<NativeCopySession*>(c);
			return s.live(e) && s.fPlatform.exclusiveBcs0(s.fPlatform.cookie,e) && s.live(e);
		},enter,leave};
}
bool NativeCopySession::enter(void* c,uint64_t e,bool recovery)
{
	return static_cast<NativeCopySession*>(c)->fDma.enter(e,recovery);
}
bool NativeCopySession::leave(void* c,uint64_t e,bool recovery)
{
	return static_cast<NativeCopySession*>(c)->fDma.leave(e,recovery);
}
bool NativeCopySession::powered(uint64_t epoch)
{
	return epoch && fEpoch==epoch && fPlatform.heldAndPowered(fPlatform.cookie,epoch)
		&& fDma.verify(epoch) && fWake.held(epoch);
}
bool NativeCopySession::live(uint64_t epoch)
{
	return fCache.live(epoch);
}
int32_t NativeCopySession::start(DmaRange regs,GgttSpan allowed,NativeWakeProfile wake)
{
	if (fActive) {
		fDma.reportFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,N150_FAIL_LEASE_BUSY,B_BUSY);
		return B_BUSY;
	}
	if (!fPlatform.heldAndPowered || !fPlatform.exclusiveBcs0) {
		fDma.reportFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_HANDOFF_INCOMPLETE,B_NOT_ALLOWED);
		return B_NOT_ALLOWED;
	}
	fActive=true; // remember partial acquisition, including failed release
	const auto fail=[&](uint32_t stage,uint32_t code,status_t err) {
		return fDma.failStart(stage,code,err,B_BUSY,[&]() { return stop(); });
	};
	const auto acquired=fDma.acquire();
	if (acquired==DmaLeaseResult::Busy) {
		// This call acquired nothing. The retained epoch belongs to its
		// existing owner and must never be unwound by our failure path.
		fActive=false;
		fDma.reportFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,N150_FAIL_LEASE_BUSY,B_BUSY);
		return B_BUSY;
	}
	if (acquired!=DmaLeaseResult::Ready) {
		const status_t native=fDma.nativeStatus();
		const status_t fallback=acquired==DmaLeaseResult::Unsupported ? B_NOT_SUPPORTED:B_BAD_DATA;
		const uint32_t code=acquired==DmaLeaseResult::Unsupported ? N150_FAIL_HANDOFF_INCOMPLETE
			: acquired==DmaLeaseResult::CleanupPending ? N150_FAIL_CLEANUP_FAILED
			: N150_FAIL_IDENTITY_LEASE_REJECTED;
		return fail(N150_FAIL_STAGE_ACQUIRE_LEASE,code,native!=B_OK ? native : fallback);
	}
	const auto epoch=fEpoch=fDma.epoch();
	if (!epoch || !fPlatform.heldAndPowered(fPlatform.cookie,epoch))
		return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);

	if (!fDma.enter(epoch,false))
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	const auto parked=fWake.acquire(regs,epoch,wake);
	const bool authorized=fDma.leave(epoch,false);
	if (parked!=B_OK)
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,parked);
	if (!authorized)
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	if (!powered(epoch) || !fPlatform.exclusiveBcs0(fPlatform.cookie,epoch))
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	const auto cache=fCache.open(epoch,regs);
	if (cache!=B_OK)
		return fail(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,cache);
	if (!fDma.enter(epoch,false))
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	const auto open=fMmio.open(epoch,allowed,fColdMode);
	// Topology consumers are separate from BCS. Unavailable fuse reads
	// must never create a media capability, nor prevent a qualified BCS test.
	JobProof qualified{};
	if (open==B_OK && fAuthority.inspect
		&& fAuthority.inspect(fAuthority.cookie,qualified)==Preflight::Ready)
		fTopology.open(regs,qualified.lease);
	const bool ready=fDma.leave(epoch,false);
	if (open!=B_OK)
		return fail(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_INVALID_APERTURE,open);
	if (!ready)
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	fReady=true;
	return B_OK;
}
JobStatus NativeCopySession::prepare(uint64_t client,Pattern p)
{
	return prepareGuarded(client,[&] { return fController.queue().prepare(client,p,fController.observer()); });
}
JobStatus NativeCopySession::prepareBlt(uint64_t client,const BltRequest& request,
	const void* source,void* destination)
{
	return prepareGuarded(client,[&] {
		return fController.queue().prepareBlt(client,request,source,destination,fController.observer());
	});
}
JobStatus NativeCopySession::prepareBlt(uint64_t client,const BltBatch& request,
	const void* source,void* destination)
{
	return prepareGuarded(client,[&] {
		return fController.queue().prepareBlt(client,request,source,destination,fController.observer());
	});
}
#ifdef N150_DESKTOP_SESSION
JobStatus NativeCopySession::prepareBlt(uint64_t client,const FrameList& request,
	const void* source,void* destination)
{
	return prepareGuarded(client,[&] {
		return fController.queue().prepareBlt(client,request,source,destination,fController.observer());
	});
}
#endif
JobStatus NativeCopySession::submit(uint64_t client,uint64_t deadline,uint64_t clockFloor)
{
	// The boot clock also brackets the independently bounded GGTT search.
	if (fReady && clockFloor && (clockFloor<fMmio.fLast
		|| (fMmio.fTimeline && !fMmio.fTimeline->observe(clockFloor)))) {
		rejectStart("submit_clock",B_BAD_DATA);
		return cancel(client);
	}
	if (!fReady || !fDma.enter(fEpoch,false)) {
		fController.reject(JobRefusal::Lease,fReady ? "submit_enter":"submit_not_ready",B_NOT_ALLOWED);
		return fReady ? cancel(client):JobStatus::Blocked;
	}
	fMmio.limitWrites(deadline,clockFloor);
	const auto result=fController.queue().submit(client,deadline,fController.observer());
	if (result==JobStatus::PublicationUncertain && !fMmio.fSubmit.reason)
		fMmio.fSubmit.fail(fMmio.fLoadConfirmed ? SubmissionTrace::Load : fMmio.nextStage(),
			fMmio.mappingFault()
			? SubmissionTrace::Pte : SubmissionTrace::Owner);
	fMmio.limitWrites(0);
	// Never hide a completed LOAD: even if leave observes poison the caller
	// must poll a confirmed submission, or retain an uncertain one.
	(void)fDma.leave(fEpoch,false);
	return result;
}
JobStatus NativeCopySession::poll(Check& c,const uint64_t* entryClock)
{
	// A refused stop() blocks new work, not retirement of an existing job.
	if (!fEpoch || fDevicesReleased) return JobStatus::Blocked;
	// Even a Busy response must keep the new lower bound on this
	// serialized boot path. A rollback must not reach a retry.
	if (entryClock && fMmio.fTimeline && !fMmio.fTimeline->observe(*entryClock))
		return JobStatus::Quarantine;
	if (!fDma.enter(fEpoch,true)) return JobStatus::Quarantine;
	const auto result=fController.queue().poll(c,entryClock);
	if (fMmio.fPollReason==SubmissionTrace::RetireFailed) {
		const auto issue=fController.queue().receiptIssue();
		if (issue==CopyJob::ReceiptIssue::Csb) fMmio.fPollReason=SubmissionTrace::Csb;
		if (issue==CopyJob::ReceiptIssue::Data) fMmio.fPollReason=SubmissionTrace::Content;
	}
	if (result==JobStatus::Quarantine) fMmio.pollFailure();
	if (result==JobStatus::CleanupPending && fMmio.fSubmit.sqRestored && !fMmio.fSubmit.restored)
		fMmio.fSubmit.fail(SubmissionTrace::Park,SubmissionTrace::Content);
	// A loss observed on exit cannot unretire an already checked pair.
	// The DMA owner records custody loss separately and refuses stop().
	if (!fDma.leave(fEpoch,true) && result!=JobStatus::Verified
		&& result!=JobStatus::Mismatch && result!=JobStatus::CleanupPending)
		return JobStatus::Quarantine;
	return result;
}
JobStatus NativeCopySession::cancel(uint64_t client)
{
	if (!fEpoch || fDevicesReleased) return JobStatus::Blocked;
	if (!fDma.enter(fEpoch,true)) return JobStatus::CleanupPending;
	const auto result=fController.queue().close(client);
	if (!fDma.leave(fEpoch,true)) return JobStatus::CleanupPending;
	return result;
}
// The render service has no boot-exercise wrapper. Record the first
// operational failure while its custody state is still distinguishable.
// stop() independently reports cleanup and must never mask that cause.
void NativeCopySession::reportRenderFailure(JobStatus state)
{
	if (state==JobStatus::Mismatch)
		fDma.reportFailure(N150_FAIL_STAGE_GPU_VERIFICATION,N150_FAIL_GPU_DATA_MISMATCH,B_BAD_DATA);
	else if (state==JobStatus::PublicationUncertain)
		fDma.reportFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_GPU_SUBMISSION_UNCERTAIN,B_BUSY);
	else if (state==JobStatus::Quarantine) {
		const bool outstanding=fMmio.fLoadConfirmed && !fMmio.fSubmit.retired;
		fDma.reportFailure(N150_FAIL_STAGE_DMA_TRANSITION,outstanding
			? N150_FAIL_GPU_RETIREMENT_UNCERTAIN : N150_FAIL_REGISTER_TRANSITION_REFUSED,B_BUSY);
	}
}

int32_t NativeCopySession::stop()
{
	if (!fActive) return B_OK;
	fReady=false;
	const auto retained=[&](status_t status) {
		if (fMmio.fLoadConfirmed && !fMmio.fSubmit.retired) fMmio.pollFailure();
		if (fMmio.fImage && fMmio.fImage->gt.failed()
			&& fMmio.fImage->gt.phase<=GtFault::Bind)
			fMmio.fSubmit.fail(SubmissionTrace::Admission,SubmissionTrace::GtFault);
		if (fMmio.fImage && fMmio.fImage->ctl.failed()
			&& fMmio.fImage->ctl.phase<=GtFault::Bind)
			fMmio.fSubmit.fail(SubmissionTrace::Admission,SubmissionTrace::Engine);
		fMmio.failReturn(SubmissionTrace::Release,SubmissionTrace::ReleaseFailed);
		fDma.reportFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,status);
		fDma.reportCleanup(status);
		return B_BUSY;
	};
	// A refused recovery pin leaves mappings, power and all parent references
	// intact. Serialize stop with prepare/submit. Polling remains permitted
	// after an unretired command prevented stop from completing.
	if (fEpoch && !fDevicesReleased) {
		if (!fDma.enter(fEpoch,true)) return retained(B_BUSY);
		status_t status=fController.queue().retryCleanup()==JobStatus::Ready ? B_OK:B_BUSY;
		if (status==B_OK) status=fTopology.close();
		// No GT read is allowed after dropping the GT request. Carry
		// only the read-only view through cache rollback. An early
		// refusal before activation still permits a no-work unwind.
		const auto* image=fMmio.fImage && fMmio.fImage->epoch ? fMmio.fImage:nullptr;
		if (status==B_OK && !fClientClosed) {
			status=fMmio.closeDevice(image!=nullptr);
			fClientClosed=status==B_OK;
		}
		if (status==B_OK) status=fCache.close();
		if (status==B_OK) status=fWake.release(fEpoch,true,{image,
			static_cast<const volatile uint32_t*>(fMmio.fGuc),
			static_cast<const volatile uint32_t*>(fMmio.fWatch),
			static_cast<const volatile uint32_t*>(fMmio.fDomain)});
		if (status==B_OK) status=fMmio.dropGt();
		const bool safe=fDma.leave(fEpoch,true);
		if (status!=B_OK || !safe) return retained(status!=B_OK ? status:B_BUSY);
		fDevicesReleased=true;
	}
	// Release the platform last and only once the final pin is discharged.
	if (!fDma.release()) return retained(B_BUSY);
	fDma.reportCleanup(B_OK);
	fEpoch=0; fActive=false; fDevicesReleased=false; fClientClosed=false;
	return B_OK;
}
}
