// SPDX-License-Identifier: MIT
// One external owner, including a distinct-pixel scroll that used to
// require 30 x 38 synchronous submissions. No physical panel or GPU.
static void boundedDesktop()
{
	constexpr unsigned w=1920,h=1200,p=4*w;
	for (unsigned angle:{90u,270u}) {
		Bytes logical(p*h),panel(p*h,0xa7);
		for (unsigned i=0;i<w*h;++i) {
			const uint32_t v=0xff000000u|i;
			memcpy(logical.data()+i*4,&v,4);
		}
		auto expected=logical;
		const auto frozen=panel;
		Surface back{logical.data(),logical.size(),w,h,p};
		Surface oracle{expected.data(),expected.size(),w,h,p};
		Surface front{panel.data(),panel.size(),h,w,4*h};
		DesktopQueue q;
		const auto before=attempts,prior=opens;
		const Rect all{0,0,w-1,h-1};
		DesktopQueue::ScrollTicket ticket{};
		assert(!q.prepareScroll(back,front,angle,1,all,1,1,0,ticket));
		assert(!q.prepareScroll(back,front,angle,1,{0,0,683,3},1,1,0,ticket));
		assert(!q.prepareScroll(back,front,angle,1,{0,0,1,1},1,1,0,ticket,
			static_cast<DesktopQueue::ScrollMode>(42)));
		assert(!ticket.serial && logical==expected && !q.traffic().controls);
		reference(oracle,1,1,oracle,all,255);
		assert(q.tryBlt(back,front,angle,1,all,1,1,nullptr,1));
		assert(q.traffic().cpuScrollPixels==(w-1)*(h-1));
		assert(opens==prior && attempts==before && logical==expected && !q.active());
		const auto run=[&](Rect r,int x,int y,unsigned jobs) {
			const auto old=attempts;
			reference(oracle,x,y,oracle,r,255);
			assert(q.tryBlt(back,front,angle,1,r,x,y,nullptr,2));
			assert(attempts==old+jobs && logical==expected && panel==frozen);
		};
		run({0,0,1919,1},1,0,1);
		run({2,0,1,1199},2,1,1);
		run({4,6,1024,2},5,7,1);
		const auto traffic=q.traffic();
		run(all,1,1,0);
		run({1,1,w-1,h-1},0,0,0);
		run({0,0,1025,2},2,3,0);
		assert(q.active() && opens==prior+1 && q.traffic().controls==traffic.controls
			&& q.counts().cpuPixels==uint64_t(w-1)*(h-1)*3+2050);
		run({0,0,128,64},1,1,4);
		const auto cpu=q.counts().cpuPixels;
		const auto verified=q.counts().verifiedPixels;
		const uint32_t color=0xff134680;
		const Rect area{4,5,1913,1191};
		assert(q.tryBlt(back,front,angle,1,area,4,5,&color,3));
		for (unsigned y=5;y<5+area.height;++y)
			for (unsigned x=4;x<4+area.width;++x)
				memcpy(expected.data()+y*p+x*4,&color,4);
		assert(logical==expected && panel==frozen && attempts==before+8);
		assert(q.counts().verifiedPixels==verified+2048
			&& q.counts().cpuPixels==cpu+area.width*area.height-2048);
		const auto grouped=q.traffic().groupedOps;
		const auto movedCpu=q.traffic().cpuScrollPixels;
		assert(movedCpu==cpu); // count neither fill replicas nor failed private work
		loseCopyAck=true;
		run({0,0,1,h-1},0,1,1);
		assert(q.traffic().cpuScrollPixels==movedCpu+h-1);
		assert(q.traffic().groupedOps==grouped+1 && unknownCopy && !q.active()
			&& q.counts().backendFailures==1 && q.close());
		unknownCopy=false;
		clean();
		printf("PASS TL17 desktop %u deg, stripes 30+38+16 -> 3 LOAD, "
			"distinct scroll 2x1140 -> 0 (CPU), ragged fill 1 + CPU, "
			"lost stripe no replay, entire buffers equal\n",angle);
	}
}
