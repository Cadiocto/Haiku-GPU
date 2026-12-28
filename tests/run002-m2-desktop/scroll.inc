// SPDX-License-Identifier: MIT
// NativeRenderDriver + CopyJob fixture. The engine is simulated. Snapshots,
// verification, application writes and quarter-turn stores are production code.
#include <thread>
#include <ctime>
static void preparedDesktop()
{
	using Ticket=DesktopQueue::ScrollTicket;
	using Progress=DesktopQueue::Progress;
	using namespace m2meter;
	constexpr unsigned w=1920,h=1200,p=4*w+11,guard=67;
	Bytes logical(p*h+guard*2,0xdf),panel(4*w*h+guard*2,0x62);
	Surface back{logical.data()+guard,p*h,w,h,p};
	Surface front{panel.data()+guard,4*w*h,h,w,4*h};
	for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
		const uint32_t v=0xff000000u|(y*w+x);
		memcpy(back.pixels+y*p+x*4,&v,4);
	}
	auto expected=logical,rotated=panel;
	Surface oracle{expected.data()+guard,p*h,w,h,p};
	DesktopQueue q;
	DesktopQueue::Receipt out{};
	Ticket t{};
	const Rect all{0,0,w-1,h-1},reverse{1,1,w-1,h-1};
	auto shortBack=back;
	shortBack.bytes-=12;
	assert(!q.prepareScroll(shortBack,front,270,1,all,1,1,0,t));
	assert(!q.prepareScroll(back,front,270,1,all,2,1,0,t));
	assert(!q.prepareScroll(back,front,270,1,all,0,0,0,t));
	assert(!q.prepareScroll(back,front,270,1,{1,1,UINT32_MAX,1},1,2,0,t));
	assert(!t.serial);
	const auto cpu=[]() {
		timespec stamp{};
		assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&stamp)==0);
		return uint64_t(stamp.tv_sec)*1000000000+stamp.tv_nsec;
	};
	const auto run=[&](const char* label,Rect r,int dx,int dy,unsigned angle,
		uint64_t generation,unsigned wanted,unsigned fresh) {
		const auto frozen=logical;
		const auto old=t;
		auto traffic=q.traffic();
		auto counts=q.counts();
		const auto prior=attempts;
		auto meter=total;
		const auto start=Clock::now();
		const auto cpuStart=cpu();
		assert(q.prepareScroll(back,front,angle,generation,r,dx,dy,0,t,DesktopQueue::ScrollMode::Exhaustive));
		const auto captureCpu=cpu()-cpuStart;
		const auto captured=Clock::now();
		assert(!q.close() && !q.cancelScroll(old));
		assert(q.advanceScroll(old)==Progress::Rejected);
		assert(!q.tryBlt(back,front,angle,generation,r,dx,dy,nullptr,1,&t));
		assert(!q.prepareScroll(back,front,angle,generation,r,dx,dy,1,t));
		uint64_t workerCpu=0,workerWall=0;
		std::thread worker([&]{
			const auto dispatch=Clock::now();
			const auto began=cpu();
			Progress state;
			do {
				const auto count=attempts;
				state=q.advanceScroll(t);
				assert(attempts-count<=1);
			} while (state==Progress::More);
			assert(state==Progress::Ready);
			workerCpu=cpu()-began;
			workerWall=nanos(Clock::now()-dispatch);
		});
		const Rect damage{dx,dy,r.width,r.height};
		assert(q.presentCompleted(back,front,angle,generation,{generation,true},&damage,1,out)
			==DesktopQueue::Transfer::Held);
		assert(q.counts().verifiedPixels==counts.verifiedPixels && q.traffic().controls==traffic.controls);
		worker.join();
		assert(q.advanceScroll(t)==Progress::Rejected);
		assert(!q.tryBlt(back,front,angle,generation+1,r,dx,dy,nullptr,2,&t));
		assert(!q.tryBlt(back,front,angle,generation,r,dx+1,dy,nullptr,2,&t));
		assert(!q.tryBlt(back,front,angle,generation,r,dx,dy,nullptr,2,&old));
		assert(logical==frozen && panel==rotated);
		const auto commit=Clock::now();
		const auto commitCpu=cpu();
		assert(q.tryBlt(back,front,angle,generation,r,dx,dy,nullptr,3,&t));
		const auto publishCpu=cpu()-commitCpu;
		const auto published=Clock::now();
		assert(!q.tryBlt(back,front,angle,generation,r,dx,dy,nullptr,3,&t));
		const auto rotation=Clock::now();
		const auto rotationCpu=cpu();
		assert(q.presentCompleted(back,front,angle,generation,{generation,true},&damage,1,out)
			==DesktopQueue::Transfer::Published);
		const auto used=captureCpu+workerCpu+publishCpu+(cpu()-rotationCpu);
		const auto end=Clock::now();
		// Exclude negative controls, oracle reads and thread construction
		// from both CPU and wall time. This is active time, not UI latency.
		const auto active=nanos(captured-start)+workerWall+nanos(published-commit)+nanos(end-rotation);
		const auto covered=r.width*r.height;
		assert(out.pixels==covered && q.active() && attempts-prior==wanted);
		assert(q.counts().verifiedPixels-counts.verifiedPixels==fresh);
		assert(q.counts().cpuPixels-counts.cpuPixels==covered-fresh);
		assert(q.traffic().cachedScrollPixels-traffic.cachedScrollPixels==covered-fresh);
		assert(q.traffic().packets-traffic.packets==wanted && total.blits-meter.blits==wanted);
		assert(total.controls-meter.controls==q.traffic().controls-traffic.controls);
		assert(total.download-meter.download==wanted*16384u);
		// Independent scalar oracle and both full allocations including
		// front guards, logical padding, unchanged holes and all four bytes.
		reference(oracle,dx,dy,oracle,r,255);
		for (unsigned y=dy;y<dy+r.height;++y) for (unsigned x=dx;x<dx+r.width;++x) {
			const auto at=angle==90 ? x*h+h-1-y:(w-1-x)*h+y;
			memcpy(rotated.data()+guard+at*4,oracle.pixels+y*p+x*4,4);
		}
		assert(logical==expected && panel==rotated);
		// A second reference uses the production CPU-only row mover.
		auto stock=frozen;
		Surface cpuBack=back;
		cpuBack.pixels=stock.data()+guard;
		TiledRenderer sw;
		const auto begin=Clock::now();
		assert(sw.copy(cpuBack,dx,dy,cpuBack,r));
		const auto cost=nanos(Clock::now()-begin);
		assert(stock==logical && sw.counts().cpuPixels==covered && !sw.traffic().controls);
		using U=unsigned long long;
		printf("SCROLL %s angle=%u model_only=1 exact=1 px=%u BLT=LOAD=%u "
			"controls=%llu upload_B=%llu read_B=%llu fresh=%u cpu_reuse=%u "
			"snapshot_ns=%llu worker_wall_ns=%llu commit_ns=%llu rotate_ns=%llu "
			"cpu_copy_ns=%llu measured_cpu_pct=%.2f\n",label,angle,covered,wanted,
			U(total.controls-meter.controls),U(total.upload-meter.upload),
			U(total.download-meter.download),fresh,covered-fresh,U(nanos(captured-start)),
			U(workerWall),U(nanos(published-commit)),U(nanos(end-rotation)),
			U(cost),100.0*used/active);
	};
	run("cold",all,1,1,270,1,1124,2300881);
	run("return",reverse,0,0,270,1,0,0);
	// Three non-adjacent edits, including the final pixel of the source.
	for (const auto i:{0u,37*p+133*4,1198*p+1918*4}) {
		back.pixels[i]^=0x40;
		oracle.pixels[i]^=0x40;
	}
	run("sparse",all,1,1,270,1,1,3);
	// A new binding invalidates reuse even when addresses are unchanged.
	const Rect piece{2,3,111,70};
	run("remap",piece,3,4,90,2,4,7770);
	assert(!q.prepareScroll(back,front,90,1,piece,3,4,0,t));
	assert(q.prepareScroll(back,front,90,2,all,1,1,0,t,DesktopQueue::ScrollMode::Exhaustive));
	assert(q.advanceScroll(t)==Progress::More && q.cancelScroll(t));
	assert(q.advanceScroll(t)==Progress::Rejected && !q.cancelScroll(t));
	const Rect edge{0,0,32,1};
	assert(q.prepareScroll(back,front,90,2,edge,0,1,0,t));
	assert(q.advanceScroll(t)==Progress::Ready);
	back.pixels[31*4]^=1;
	oracle.pixels[31*4]^=1;
	assert(!q.tryBlt(back,front,90,2,edge,0,1,nullptr,1,&t));
	assert(logical==expected && panel==rotated && !q.cancelScroll(t));
	assert(q.prepareScroll(back,front,90,2,all,1,1,0,t,DesktopQueue::ScrollMode::Exhaustive));
	assert(q.advanceScroll(t)==Progress::More);
	loseCopyAck=true;
	const auto old=attempts;
	assert(q.advanceScroll(t)==Progress::Failed && unknownCopy);
	assert(q.advanceScroll(t)==Progress::Rejected && attempts==old+1);
	assert(!q.tryBlt(back,front,90,2,all,1,1,nullptr,1,&t));
	assert(q.cancelScroll(t) && logical==expected && panel==rotated);
	assert(q.traffic().discardedScrolls==3 && !q.active() && q.counts().backendFailures==1);
	assert(q.close());
	unknownCopy=false;
	clean();
	// Real synchronous tryBlt route: an odd-pitched, overlapping 129x65
	// copy needs 5 packed LOADs instead of the 9 rectangular tiles. Lose
	// each reply in turn, including after a fully verified prefix.
	const Rect ragged{19,23,129,65};
	for (unsigned lost=0;lost<=5;++lost) {
		DesktopQueue sync;
		const auto before=attempts;
		loseAt=lost ? before+lost:0;
		reference(oracle,23,29,oracle,ragged,255);
		assert(sync.tryBlt(back,front,90,3,ragged,23,29,nullptr,1));
		assert(logical==expected && panel==rotated && attempts-before==(lost ? lost:5));
		assert(sync.counts().verifiedPixels+sync.counts().cpuPixels==129*65);
		assert(sync.counts().verifiedTiles==(lost ? lost-1:5));
		const uint64_t fallback=lost ? 129*65-2048*(lost-1):0;
		assert(sync.counts().cpuPixels==fallback);
		printf("OVERLAP 129x65 lost=%u blt=%u cpu_px=%llu cpu_scroll_px=%llu verified=%llu\n",
			lost,attempts-before,(unsigned long long)fallback,
			(unsigned long long)sync.traffic().cpuScrollPixels,
			(unsigned long long)sync.counts().verifiedPixels);
		assert(sync.traffic().cpuScrollPixels==fallback);
		assert(sync.active()==!lost && unknownCopy==bool(lost) && sync.close());
		unknownCopy=false;
		loseAt=0;
		clean();
	}
	puts("PASS sync 129x65 overlapping Copy 9 -> 5 LOAD, all 5 lost replies, no replay");
	puts("PASS prepared scroll, stale/moving/cancelled/lost-reply held, no caller write or retry");
}
