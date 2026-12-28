// SPDX-License-Identifier: MIT
// Called after startup by the real-service harness and by the smaller driver
// fixture. The generated inputs keep the pinned DrawingEngine methods and
// the independent CPU oracle of TL16-M2-START, with no change to the scene.
#include "sequence.inc"
#include "../run002-tiled/drawing.cpp"
#include "wired.inc"
#ifdef TL16_DESKTOP
#include "wired-failure.inc"
#endif

void m2_run_desktop()
{
	deviceSequence();
	for (unsigned angle:{90u,270u}) {
		wiredScroll(angle);
		AccelerantHWInterface hw;
		hw.fRotation=angle;
		auto& queue=hw.fDesktopQueue;
		const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
		Painter painter;
		DrawingEngine engine{&painter,&hw};
		auto reference=hw.back.data,panel=hw.front.data;
		const rgb_color color{0x12,0x56,0xaa,0xfe};
		// 70x34 fill clipped to painter bounds, then diagonal scroll with
		// a source clipped against the top and left of the desktop.
		engine.FillRect({-20,-8,127,81},color);
		for (int y=7;y<=40;++y) for (int x=9;x<=78;++x)
			reference[y*W+x]=0xfe1256aa;
		assert(!painter.stock && hw.back.data==reference);
		const auto frozen=reference;
		const auto moved=engine.CopyRect({-5,-3,96,44},4,6);
		for (int y=0;y<45;++y) for (int x=0;x<97;++x)
			reference[(y+6)*W+x+4]=frozen[y*W+x];
		assert(!engine.stock && moved.right==100 && moved.bottom==50);
		assert(queue.active() && queue.counts().verifiedTiles==5);
		assert(queue.counts().cpuPixels==332 && queue.traffic().replicatedTiles==3 && !queue.counts().backendFailures);
		assert(hw.back.data==reference && hw.front.data==panel);
		DesktopQueue::Receipt out{};
		// Four strips left after excluding the software cursor.
		const Rect damage[]={{0,0,101,17},{0,17,30,7},{41,17,60,7},{0,24,101,27}};
		auto present=[&](uint64_t generation,bool ready) {
			return queue.presentCompleted(logical,front,angle,1,{generation,ready},damage,4,out);
		};
		assert(present(1,false)==DesktopQueue::Transfer::Held);
		assert(present(2,true)==DesktopQueue::Transfer::Held && hw.front.data==panel);
		assert(present(1,true)==DesktopQueue::Transfer::Published && out.pixels==101*51-11*7);
		for (int y=0;y<51;++y) for (int x=0;x<101;++x) {
			if (x>=30 && x<41 && y>=17 && y<24) continue;
			panel[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=reference[y*W+x];
		}
		assert(hw.front.data==panel && hw.back.data==reference && queue.close());
	}
	puts("PASS DrawingEngine + AccelerantHWInterface, 10 verified model BLTs and 6 CPU replicas, "
		"stale/incomplete frames held, 90/270 cursor hole, full-buffer comparison");
}
