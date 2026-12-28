// SPDX-License-Identifier: MIT
// Access the service-private owner only in the host harness. No test
// operation is exported in the kernel service or the render driver.
#include "NativeRenderService.cpp"
#include <assert.h>
#include <stdio.h>
#include "NativeVcsParkLease.h"
#include "NativeRcsParkLease.h"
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
		RcsParkReturn render{sEpoch,0x8001,8,page[0x9c/4],page[0x98/4],page[0x218/4]};
		// Inject post-eviction tuples only. No engine execution here.
		if (i==2) {
#ifdef N150_DESKTOP_VCS
			assert(sOwner->video(sEpoch) && !sOwner->video(sEpoch+1));
#endif
			page[0x30/4]=page[0x34/4]=proof.tail;
			page[0x38/4]=proof.start;
		} else {
			assert(!sOwner->resumePeer(sEpoch,i,&proof));
#ifdef N150_DESKTOP_RCS
			RenderPower a{},b{};
			GgttSpan screen{},denied[4]{};
			unsigned pat=4;
			assert(sOwner->render(sEpoch,screen,denied,pat) && pat==3 && ggttSpan(screen));
			for (auto& d:denied) assert(ggttSpan(d) && !overlaps(screen,d));
			assert(sOwner->renderPower(sEpoch,a) && sOwner->renderPower(sEpoch,b));
			Topology46d4 topo{};
			assert(sOwner->topology(topo) && topo.epoch==sEpoch && topo.canStageRcs());
			page[0x29c/4]=8;
			page[0x234/4]=1;
			NativeRcsPlatform platform;
			assert(platform.open(NativePeerSession::retainedRender(*sOwner,page),topo));
			assert(NativeRcsPlatform::unbound(&platform,sEpoch));
			assert(platform.finish() && !platform.retained() && !platform.returned().epoch);
			assert(a.valid() && b.valid() && a.eu==b.eu && a.slices==b.slices && a.dss==b.dss);
#endif
		}
		page[0x234/4]=0x8001;
		page[0x29c/4]=8;
		const auto resume=[&]() { return sOwner->resumePeer(sEpoch,i,
			i==2 ? &proof:nullptr,i==1 ? &render:nullptr); };
		for (unsigned r:{0x30u,0x34u,0x38u,0x3cu,0x234u,0x80u,0x3a0u,0x510u,0xd0u}) {
			const pid_t child=fork();
			assert(child>=0);
			if (!child) {
				page[r/4]^=1;
				assert(!resume());
				assert(sOwner->paused() && sOwner->close()==B_BUSY);
				_exit(0);
			}
			int st=0;
			assert(waitpid(child,&st,0)==child && WIFEXITED(st) && WEXITSTATUS(st)==0);
		}
		assert(resume() && !sOwner->paused());
		assert(!sOwner->resumePeer(sEpoch,i) && live());
	}
	puts("PASS peer RCS0 and VCS0, STOP BCS0, resume, exclusive epoch, no peer LOAD");
}
