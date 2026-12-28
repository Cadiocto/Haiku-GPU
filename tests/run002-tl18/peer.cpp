// SPDX-License-Identifier: MIT
// Access the service-private owner only in the host harness. No test
// operation is exported in the kernel service or the render driver.
#include "NativeRenderService.cpp"
#include <assert.h>
#include <stdio.h>
#include "NativeVcsParkLease.h"
#include <sys/wait.h>
#include <unistd.h>
#include <initializer_list>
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
		assert(sOwner->pinPeer(sEpoch,i) && sOwner->unpinPeer(sEpoch,i));
		n150_media::VcsParkReturn proof{sEpoch,0x1080000,176,0x8001};
		if (i==2) {
#ifdef N150_DESKTOP_VCS
			assert(sOwner->video(sEpoch) && !sOwner->video(sEpoch+1));
#endif
			// Inject the post-eviction tuple only. No engine execution here.
			page[0x30/4]=page[0x34/4]=proof.tail;
			page[0x38/4]=proof.start;
			page[0x234/4]=proof.status;
			page[0x29c/4]=8;
			for (unsigned r:{0x30u,0x34u,0x38u,0x3cu,0x234u,0x80u,0x3a0u,0x510u,0xd0u}) {
				const pid_t child=fork();
				assert(child>=0);
				if (!child) {
					page[r/4]^=1;
					assert(!sOwner->resumePeer(sEpoch,i,&proof));
					assert(sOwner->paused() && sOwner->close()==B_BUSY);
					_exit(0);
				}
				int st=0;
				assert(waitpid(child,&st,0)==child && WIFEXITED(st) && WEXITSTATUS(st)==0);
			}
		} else assert(!sOwner->resumePeer(sEpoch,i,&proof));
		assert(sOwner->resumePeer(sEpoch,i,i==2 ? &proof:nullptr) && !sOwner->paused());
		assert(!sOwner->resumePeer(sEpoch,i) && live());
	}
	puts("PASS peer RCS0 and VCS0, STOP BCS0, resume, exclusive epoch, no peer LOAD");
}
