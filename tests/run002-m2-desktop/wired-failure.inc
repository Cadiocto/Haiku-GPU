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
