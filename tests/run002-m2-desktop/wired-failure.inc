// SPDX-License-Identifier: MIT
// One missing completion in the real TryDesktopBlt branch. The caller still
// owns the entire unchanged bitmap and the private work is never retried.
void wiredLostReply(bool& loseAck,bool& unknown,const unsigned& attempts)
{
	for (unsigned angle:{90u,270u}) {
		AccelerantHWInterface hw;
		hw.fRotation=angle;
		auto& queue=hw.fDesktopQueue;
		for (unsigned i=0;i<W*H;++i) hw.back.data[i]=0x55000000u|i;
		const auto back=hw.back.data,panel=hw.front.data;
		const auto before=attempts;
		loseAck=true;
		for (int repeat=0;repeat<2;++repeat) {
			assert(!hw.TryDesktopBlt(&hw.back,{0,20,W-2,20},1,0,nullptr));
			assert(!loseAck && unknown && !queue.active() && attempts==before+1);
			assert(queue.traffic().discardedScrolls==1 && !queue.traffic().preparedScrolls);
			assert(!queue.counts().verifiedPixels && queue.counts().backendFailures==1);
			assert(hw.back.data==back && hw.front.data==panel);
		}
		assert(queue.close());
		unknown=false;
	}
	puts("PASS wired stripe lost reply, unchanged back/front, no replay, 90/270");
}

// The new source is four columns to the left of the previous destination.
// It can reuse a relative prefix and an overlapping suffix. Count only the
// three changed words as fresh, even across a row boundary.
void wiredOverlap(bool& loseAck,bool& unknown,const unsigned& attempts)
{
	for (unsigned angle:{90u,270u}) {
		AccelerantHWInterface hw;
		hw.fRotation=angle;
		auto& queue=hw.fDesktopQueue;
		for (unsigned i=0;i<W*H;++i) hw.back.data[i]=0x55000000u|i;
		auto expected=hw.back.data,panel=hw.front.data;
		auto copy=[&](int x,int offset,unsigned fresh) {
			const auto old=queue.counts();
			const auto prior=queue.traffic();
			const auto n=attempts;
			const auto frozen=expected;
			assert(hw.TryDesktopBlt(&hw.back,{float(x),100,float(x+1023),101},offset,0,nullptr));
			assert(attempts==n+unsigned(fresh!=0));
			assert(queue.counts().verifiedPixels-old.verifiedPixels==fresh);
			assert(queue.counts().cpuPixels-old.cpuPixels==2048-fresh);
			assert(queue.traffic().cachedScrollPixels-prior.cachedScrollPixels==2048-fresh);
			assert(!queue.traffic().cpuScrollPixels);
			const Rect damage{x+offset,100,1024,2};
			DesktopQueue::Receipt out{};
			assert(queue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
				angle,1,{1,true},&damage,1,out)==DesktopQueue::Transfer::Published);
			for (int y=100;y<=101;++y) for (int i=x;i<x+1024;++i) {
				const auto dst=i+offset;
				expected[y*W+dst]=frozen[y*W+i];
				panel[angle==90 ? dst*H+H-1-y:(W-1-dst)*H+y]=frozen[y*W+i];
			}
			assert(out.pixels==2048 && hw.back.data==expected && hw.front.data==panel);
		};
		auto edit=[&](uint32_t mask) {
			for (int i:{100*int(W)+100,101*int(W)+655,101*int(W)+1123}) {
				expected[i]^=mask;
				hw.back.data[i]^=mask;
			}
		};
		copy(100,4,2048);
		edit(0x40000000);
		copy(100,-4,3);
		copy(96,4,0);
		edit(0x20000000);
		const auto n=attempts;
		loseAck=true;
		assert(!hw.TryDesktopBlt(&hw.back,{100,100,1123,101},-4,0,nullptr));
		assert(!loseAck && unknown && !queue.active() && attempts==n+1);
		assert(queue.traffic().discardedScrolls==1 && queue.traffic().preparedScrolls==3);
		assert(queue.counts().verifiedPixels==2051 && queue.counts().cpuPixels==4093);
		assert(queue.traffic().cachedScrollPixels==4093 && queue.counts().backendFailures==1);
		assert(hw.back.data==expected && hw.front.data==panel && queue.close());
		unknown=false;
		printf("PASS overlap angle=%u 1024x2 offsets +4,-4,+4 fresh 2048,3,0 "
			"cached 0,2045,2048, failed sparse ack leaves all bytes intact\n",angle);
	}
}
