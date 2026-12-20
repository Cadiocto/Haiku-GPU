// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "NativeCopySession.h"

namespace n150_copy {
NativeCopySession::NativeCopySession(DmaSession dma,NativePowerOwner power,
	NativeHardwareFence platform,KernelBcsContextProfile profile,NativeCopyAuthority authority)
	: fPlatform(platform), fAuthority(authority), fColdMode(profile.coldModeTransitionVerified), fDma(dma), fWake(power),
	  fCache({this,[](void* c,uint64_t epoch) { return static_cast<NativeCopySession*>(c)->powered(epoch); }}),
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
	if (fActive) return B_BUSY;
	if (!fPlatform.heldAndPowered
		|| !fPlatform.exclusiveBcs0) return B_NOT_ALLOWED;
	fActive=true; // remember partial acquisition, including failed release
	const auto fail=[&](status_t err) {
		const status_t cleanup=stop();
		fDma.reportCleanup(cleanup);
		return cleanup==B_OK ? err : B_BUSY;
	};
	const auto acquired=fDma.acquire();
	if (acquired!=DmaLeaseResult::Ready) {
		const status_t native=fDma.nativeStatus();
		const status_t fallback=acquired==DmaLeaseResult::Busy ? B_BUSY
			: acquired==DmaLeaseResult::Unsupported ? B_NOT_SUPPORTED
			: B_BAD_DATA;
		return fail(native!=B_OK ? native : fallback);
	}
	const auto epoch=fEpoch=fDma.epoch();
	if (!epoch || !fPlatform.heldAndPowered(fPlatform.cookie,epoch))
		return fail(B_NOT_ALLOWED);

	const auto parked=fWake.acquire(regs,epoch,wake);
	if (parked!=B_OK) return fail(parked);
	if (!powered(epoch) || !fPlatform.exclusiveBcs0(fPlatform.cookie,epoch))
		return fail(B_NOT_ALLOWED);
	const auto cache=fCache.open(epoch,regs);
	if (cache!=B_OK) return fail(cache);
	const auto open=fMmio.open(epoch,allowed,fColdMode);
	if (open!=B_OK) return fail(open);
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
	return fReady ? fController.queue().prepare(client,p) : JobStatus::Blocked;
}
JobStatus NativeCopySession::submit(uint64_t client,uint64_t deadline)
{
	return fReady ? fController.queue().submit(client,deadline) : JobStatus::Blocked;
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
		fDma.reportCleanup(B_BUSY);
		return B_BUSY;
	}
	// Unchanged MMIO with no published command or fully retired work is
	// proven by queue cleanup; do not clear forcewake after owner revocation.
	if (fWake.release(fEpoch,true)!=B_OK || !fDma.release()) {
		fDma.reportCleanup(B_BUSY);
		return B_BUSY;
	}
	fDma.reportCleanup(B_OK);
	fEpoch=0; fActive=false;
	return B_OK;
}
}
