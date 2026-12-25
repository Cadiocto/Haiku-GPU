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
		}}),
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
		}};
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
	if (acquired!=DmaLeaseResult::Ready) {
		const status_t native=fDma.nativeStatus();
		const status_t fallback=acquired==DmaLeaseResult::Busy ? B_BUSY
			: acquired==DmaLeaseResult::Unsupported ? B_NOT_SUPPORTED
			: B_BAD_DATA;
		const uint32_t code=acquired==DmaLeaseResult::Busy ? N150_FAIL_LEASE_BUSY
			: acquired==DmaLeaseResult::Unsupported ? N150_FAIL_HANDOFF_INCOMPLETE
			: acquired==DmaLeaseResult::CleanupPending ? N150_FAIL_CLEANUP_FAILED
			: N150_FAIL_IDENTITY_LEASE_REJECTED;
		return fail(N150_FAIL_STAGE_ACQUIRE_LEASE,code,native!=B_OK ? native : fallback);
	}
	const auto epoch=fEpoch=fDma.epoch();
	if (!epoch || !fPlatform.heldAndPowered(fPlatform.cookie,epoch))
		return fail(N150_FAIL_STAGE_ACQUIRE_PROFILE,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);

	const auto parked=fWake.acquire(regs,epoch,wake);
	if (parked!=B_OK)
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ENGINE_PARK_REJECTED,parked);
	if (!powered(epoch) || !fPlatform.exclusiveBcs0(fPlatform.cookie,epoch))
		return fail(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
	const auto cache=fCache.open(epoch,regs);
	if (cache!=B_OK)
		return fail(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,cache);
	const auto open=fMmio.open(epoch,allowed,fColdMode);
	if (open!=B_OK)
		return fail(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_INVALID_APERTURE,open);
	// Topology consumers are separate from BCS. Unavailable fuse reads
	// must never create a media capability, nor prevent a qualified BCS test.
	JobProof qualified{};
	if (fAuthority.inspect && fAuthority.inspect(fAuthority.cookie,qualified)==Preflight::Ready)
		fTopology.open(regs,qualified.lease);
	fReady=true;
	return B_OK;
}
JobStatus NativeCopySession::prepare(uint64_t client,Pattern p)
{
	return fReady && !fDma.nativeStatus() ? fController.queue().prepare(client,p) : JobStatus::Blocked;
}
JobStatus NativeCopySession::prepareBlt(uint64_t client,const BltRequest& request,
	const void* source,void* destination)
{
	return fReady && !fDma.nativeStatus() ? fController.queue().prepareBlt(client,request,source,destination)
		: JobStatus::Blocked;
}
JobStatus NativeCopySession::submit(uint64_t client,uint64_t deadline)
{
	return fReady && !fDma.nativeStatus() ? fController.queue().submit(client,deadline) : JobStatus::Blocked;
}
JobStatus NativeCopySession::poll(Check& c)
{
	// A refused stop() blocks new work, not retirement of an existing job.
	return fEpoch ? fController.queue().poll(c) : JobStatus::Blocked;
}
JobStatus NativeCopySession::cancel(uint64_t client)
{
	return fEpoch ? fController.queue().close(client) : JobStatus::Blocked;
}
int32_t NativeCopySession::stop()
{
	if (!fActive) return B_OK;
	fReady=false;
	if (fController.queue().retryCleanup()!=JobStatus::Ready || fMmio.close()!=B_OK
		|| fTopology.close()!=B_OK || fCache.close()!=B_OK) {
		fDma.reportFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,B_BUSY);
		fDma.reportCleanup(B_BUSY);
		return B_BUSY;
	}
	// Unchanged MMIO with no published command or fully retired work is
	// proven by queue cleanup; do not clear forcewake after owner revocation.
	const status_t wake=fWake.release(fEpoch,true);
	const bool dmaReleased=wake==B_OK && fDma.release();
	if (wake!=B_OK || !dmaReleased) {
		const status_t cleanupStatus=wake!=B_OK ? wake : B_BUSY;
		fDma.reportFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,cleanupStatus);
		fDma.reportCleanup(cleanupStatus);
		return B_BUSY;
	}
	fDma.reportCleanup(B_OK);
	fEpoch=0; fActive=false;
	return B_OK;
}
}
