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
#ifdef N150_TEST_IRIS_OWNER
// Exercise allocation and isolated device discovery in a single test team.
bool allowTestIris=false,allowTestVideo=false;
static IrisPort& registered=sIris.port;
static const RcsFileProvider* discovery=nullptr;
// This test never executes commands, and never reports an Iris context.
void installIrisPoolFixture()
{
	using namespace n150_copy::rcs_file;
	static RcsFileProvider table{&gN150RenderService,
		[](void*,uint64_t id){return allowTestIris && id && team_get_current_team_id()==54;},
		[](void*,Device& d){
			d={128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{}};
			return true;
		},
		[](void*,Hardware& h){h={19200000,6,{0xfff,0xfff},true};return true;},
		[](void*,const Job&,Ticket&){return Event::Refused;},
		[](void*,const Ticket&,int64_t,Ticket&){return Event::Lost;}};
	assert(!hasIrisPoolOwner(nullptr) && !hasIrisPoolOwner(&table));
	table.releaseCompleted=[](void*,const Ticket&){return false;};
	table.fixedSceneOnly=true;
	assert(!hasIrisPoolOwner(&table));
	table.fixedSceneOnly=false;
	assert(!hasIrisPoolOwner(&table)); // Inaccessible provider must not enlarge the seal.
	table.allowClient=[](void*,int32_t team,uint64_t epoch,uint32_t serial){
		return allowTestIris && team==54 && epoch && epoch==sEpoch && serial;
	};
	assert(hasIrisPoolOwner(&table));
	table.clockNs=[](void*) -> int64_t {return system_time()*1000;};
	discovery=&table;
	extern void irisPreflight();
	irisPreflight();
	assert(!gN150RenderService.rcs);
	gN150RenderService.allowVideoClient=[](int32_t team,uint64_t epoch,uint32_t serial) {
		return allowTestVideo && (team==54 || team==55) && epoch && epoch==sEpoch && serial;
	};
}
#endif
#ifdef N150_TEST_IRIS_OWNER
#include "iris-peer.inc"
#endif
#ifdef N150_TEST_MEDIA_OWNER
#include "media-peer.inc"
#endif
#ifdef N150_TEST_NO_POLICY
#include "qualification-peer.inc"
#include "iris-board.inc"
#endif
static void testPeerFrames(unsigned i)
{
	auto pid=fork();
	assert(pid>=0);
	if (!pid) {
		uint32_t serial=0;
		bool delegated=false;
		assert(clientBinding(true,&serial,&delegated)==B_OK && !delegated);
		n150_frame_command q{};
		q.version=N150_FRAME_VERSION;
		q.operation=N150_FRAME_ACQUIRE;
		assert(runFrame(serial,q)==B_OK);
		static uint32_t src[N150_FRAME_BYTES/4],dst[N150_FRAME_BYTES/4];
		q.operation=N150_FRAME_REGIONS;
		q.input=uintptr_t(src);
		q.output=uintptr_t(dst);
		q.submitted=q.count=1;
		q.rect[0]={0,0,32,8,0,0,0xff556677,N150_FRAME_FILL};
		auto initial=q;
		{
			SessionGuard guard;
			assert(sOwner->pausePeer(sEpoch,i));
		}
		auto malformed=q;
		++malformed.generation;
		assert(runFrame(serial,malformed)==B_BAD_VALUE);
		malformed=q;
		malformed.operation=N150_FRAME_DEFERRED;
		assert(runFrame(serial,malformed)==B_BAD_VALUE);
		assert(runFrame(serial,q)==B_OK);
		auto expect=initial;
		expect.operation=N150_FRAME_DEFERRED;
		expect.submitted=0;
		assert(!memcmp(&q,&expect,sizeof(q)) && !dst[0] && !dst[31]);
		{
			SessionGuard guard;
			assert(sOwner->peerHeld(sEpoch,i) && sOwner->resumePeer(sEpoch,i));
		}
		q=initial;
		q.rect[0].color=0xff556678;
		assert(runFrame(serial,q)==B_OK && q.completed==1 && q.verified==1);
		assert(dst[0]==q.rect[0].color && dst[31]==dst[0] && !dst[32]);
		assert(clientBinding(false,&serial,&delegated)==B_OK);
		_exit(0);
	}
	int status=0;
	assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0);
}
#if defined(N150_TEST_IRIS_OWNER) || defined(N150_TEST_MEDIA_OWNER)
static void testReservedPeer(unsigned op)
{
	const auto pid=fork();
	assert(pid>=0);
	if (!pid) {
		extern void reservedClient(unsigned);
		reservedClient(op);
		assert(!sOwner->paused() && !sQuarantined && sOwner->active(sEpoch));
#ifdef N150_TEST_IRIS_OWNER
		assert(sIris.policyHeld && !sPeerSession.renderTried() && !irisClaims
			&& !sIris.serial && !sIris.peer.retained() && !pendingDpc);
#endif
#ifdef N150_TEST_MEDIA_OWNER
		assert(sMedia.module && !sPeerSession.videoTried() && !mediaClaims
			&& !sMedia.claimed && !sMedia.spent && !sMedia.uncertain);
#endif
		_exit(0);
	}
	int status=0;
	assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
	printf("PASS private reservation op=%u denied without peer access, BCS file and sequence retained, GPU=NOT_RUN\n",op);
}
#endif
void testDesktopPeers()
{
#ifdef N150_TEST_IRIS_OWNER
	testReservedPeer(N150_FRAME_RCS_DRAW);
#endif
#ifdef N150_TEST_MEDIA_OWNER
	testReservedPeer(N150_FRAME_VCS_IDR);
	testReservedPeer(N150_FRAME_VCS_IP);
	forkMediaPeer();
#endif
#ifdef N150_TEST_NO_POLICY
	testQualification();
#endif
	testPeerFrames(1);
	testPeerFrames(2);
	puts("PASS two paused peers, REGIONS deferred, fresh BLT after resume, no sequence gap");
#ifdef N150_TEST_IRIS_OWNER
	forkIrisPeer();
#endif
	SessionGuard guard;
	assert(live() && sOwner && sEpoch);
#ifdef N150_TEST_IRIS_OWNER
	assert(registered.bind(discovery));
#endif
	assert(!sOwner->pausePeer(sEpoch,0) && !sOwner->pausePeer(sEpoch+1,1));
	for (unsigned i=1;i<=2;++i) {
		auto* page=sOwner->pausePeer(sEpoch,i);
		assert(page && (page[0x9c/4]&0x300u)==0x300u);
		assert(sOwner->paused() && sOwner->peerHeld(sEpoch,i));
		assert(!sOwner->peerHeld(sEpoch,3-i) && !sOwner->peerHeld(sEpoch+1,i));
		assert(!sOwner->pausePeer(sEpoch,i) && !sOwner->resumePeer(sEpoch,3-i));
		assert(sOwner->close()==B_BUSY && sOwner->cancel(1)==JobStatus::Busy);
		assert(sOwner->pinPeer(sEpoch,i) && sOwner->unpinPeer(sEpoch,i));
		n150_media::VcsParkReturn proof{sEpoch,0x1080000,176,0x8001,3,3};
		RcsParkReturn render{sEpoch,0x8001,8,page[0x9c/4],page[0x98/4],page[0x218/4],1,7};
		// Inject post-eviction tuples only. No engine execution here.
		if (i==2) {
#ifdef N150_DESKTOP_VCS
			assert(sOwner->video(sEpoch) && !sOwner->video(sEpoch+1));
			assert(sOwner->video(sEpoch)->hasPredictionPool());
			auto& b=*sOwner->video(sEpoch);
			assert(b.hasHcpPool()==bool(gN150RenderService.allowVideoClient));
#ifdef N150_TEST_IRIS_OWNER
			using namespace n150_media;
			const auto available=[](void* p,uint64_t e){
				return p==sOwner && sOwner->peerHeld(e,2);
			};
			const auto reject=[](void*,uint64_t,uint64_t,uint64_t,unsigned){ return false; };
			AvcLayout avc{};
			AvcMemory image{},bad{};
			assert(avc.configure(1920,1088,true));
			assert(b.borrowPool(sEpoch,avc,20,image)==B_OK && !b.hcp());
			const auto base=image.object[AvcLayout::Output].iova;
			extern void checkVideoMap(uint64_t);
			checkVideoMap(image.object[AvcLayout::Tables].iova);
			assert(b.borrowHcp(sEpoch,3840,2160,3,sOwner,reject,bad)==B_BUSY);
			assert(b.giveBack(sEpoch,available,sOwner)==B_OK);
			assert(b.borrowHcp(sEpoch,3840,2160,20,sOwner,reject,bad)==B_NOT_ALLOWED);
			assert(b.borrowHcp(sEpoch,3840,2160,3,sOwner,reject,image)==B_OK && b.hcp());
			assert(image.object[AvcLayout::Output].iova==base
				&& image.object[AvcLayout::Output].bytes==3*3840*2176*3);
			assert(b.borrowPool(sEpoch,avc,20,bad)==B_BUSY);
			assert(b.giveBack(sEpoch,available,sOwner)==B_OK && b.releasable());
			puts("PASS joint AVC 20x1088p and HCP 3x2160p under one seal, no simultaneous borrower");
#endif
#endif
			page[0x30/4]=page[0x34/4]=proof.tail;
			page[0x38/4]=proof.start;
		} else {
			assert(!sOwner->resumePeer(sEpoch,i,&proof));
#ifdef N150_DESKTOP_RCS
#ifdef N150_DESKTOP_IRIS
			const auto noReceipt=[](void*,uint64_t,const rcs_file::Ticket&) { return false; };
			assert(!sOwner->borrowIris(sEpoch+1,&render,noReceipt));
			assert(!sOwner->borrowIris(sEpoch,&render,nullptr));
			auto* vm=sOwner->borrowIris(sEpoch,&render,noReceipt);
#ifndef N150_TEST_IRIS_OWNER
			assert(!vm && !gN150RenderService.rcs);
			puts("PASS joint Iris no provider, no private allocation or borrow, GPU=NOT_RUN");
#else
			assert(vm && !sOwner->borrowIris(sEpoch,&render,noReceipt));
			assert(!sOwner->returnIris(sEpoch,&proof));
			alignas(4096) static uint64_t payload[2][512];
			rcs_file::Binding objects[]={{1,4096,0x400000,false,payload[0]},
				{2,4096,0x500000,true,payload[1]}};
			rcs_file::Job job{sEpoch,1,1,1,0,8,2,objects};
			auto* image=vm->snapshot(sEpoch,job);
			assert(image && image->intact() && image->root());
			extern void checkIrisMap(uint64_t);
			checkIrisMap(image->root());
			assert(!sOwner->resumePeer(sEpoch,1));
			assert(!sOwner->returnIris(sEpoch,&render) && !vm->cancel(sEpoch+1));
			assert(vm->cancel(sEpoch) && sOwner->returnIris(sEpoch,&render));
			assert(!vm->snapshot(sEpoch,job));
			puts("PASS joint Iris 5248 private pages, 4 guards, cancel before bind, GPU=NOT_RUN");
#endif
#endif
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
#ifdef N150_DESKTOP_RCS
		if (i==1) {
			auto* again=sOwner->pausePeer(sEpoch,1);
			assert(again && sOwner->peerHeld(sEpoch,1));
			assert(!resume() && sOwner->paused());
			auto newer=render;
			++newer.tag;
			assert(!sOwner->resumePeer(sEpoch,1,nullptr,&newer));
			++newer.serial;
			--newer.tag;
			assert(!sOwner->resumePeer(sEpoch,1,nullptr,&newer));
			RenderPower power{};
			assert(sOwner->renderPower(sEpoch,power) && power.valid());
			Topology46d4 topo{};
			assert(sOwner->topology(topo));
			NativeRcsPlatform next;
			assert(next.open(NativePeerSession::retainedRender(*sOwner,again),topo,&render));
			assert(next.finish() && !next.returned().epoch);
			++newer.tag;
			assert(newer.newer(render) && sOwner->resumePeer(sEpoch,1,nullptr,&newer));
			assert(!sOwner->paused() && live());
			puts("PASS second RCS peer pause, sticky status, stale grant and tag rejected, no peer LOAD");
		}
#endif
		if (i==2) {
			auto* again=sOwner->pausePeer(sEpoch,2);
			assert(again && sOwner->peerHeld(sEpoch,2) && !sOwner->peerHeld(sEpoch,1));
			assert(!resume() && sOwner->paused());
			auto newer=proof;
			newer.id+=3;
			assert(!sOwner->resumePeer(sEpoch,2,&newer));
			newer.serial+=3;
			newer.id=proof.id;
			assert(!sOwner->resumePeer(sEpoch,2,&newer));
			newer.id+=3;
			assert(newer.newer(proof) && sOwner->resumePeer(sEpoch,2,&newer));
			assert(live() && !sOwner->paused() && !sOwner->resumePeer(sEpoch,2,&newer));
			puts("PASS second VCS peer pause, stale serial and CSB rejected, no peer LOAD");
		}
	}
	puts("PASS peer RCS0 and VCS0, STOP BCS0, resume, exclusive epoch, no peer LOAD");
}
