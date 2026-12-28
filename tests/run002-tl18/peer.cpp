// SPDX-License-Identifier: MIT
// Access the service-private owner only in the host harness. No test
// operation is exported in the kernel service or the render driver.
#include "NativeRenderService.cpp"
#include <assert.h>
#include <stdio.h>
void testDesktopPeers()
{
	SessionGuard guard;
	assert(live() && sOwner && sEpoch);
	assert(!sOwner->pausePeer(sEpoch,0) && !sOwner->pausePeer(sEpoch+1,1));
	for (unsigned i=1;i<=2;++i) {
		auto* page=sOwner->pausePeer(sEpoch,i);
		assert(page && (page[0x9c/4]&0x300u)==0x300u);
		assert(sOwner->paused() && sOwner->peerHeld(sEpoch,i));
		assert(!sOwner->peerHeld(sEpoch,3-i) && !sOwner->peerHeld(sEpoch+1,i));
		assert(!sOwner->pausePeer(sEpoch,i) && !sOwner->resumePeer(sEpoch,3-i));
		assert(sOwner->close()==B_BUSY && sOwner->cancel(1)==JobStatus::Busy);
		assert(sOwner->resumePeer(sEpoch,i) && !sOwner->paused());
		assert(!sOwner->resumePeer(sEpoch,i) && live());
	}
	puts("PASS peer RCS0 and VCS0, STOP BCS0, resume, exclusive epoch, no peer LOAD");
}
