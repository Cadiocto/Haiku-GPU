// SPDX-License-Identifier: MIT
// Compare the staged opaque compositor path to the exact upstream software
// methods, then independently rotate the damage into a full panel reference.
void tl18LayerScene()
{
	using namespace n150_render;
	using Clock=std::chrono::steady_clock;
	constexpr int W=1920,H=1200;
	const auto region=[](std::initializer_list<clipping_rect> spans) {
		BRegion r;
		r.pieces=0;
		for (auto b:spans) r.spans[r.pieces++]=b;
		if (r.pieces==1) {
			auto b=r.spans[0];
			r.clip={float(b.left),float(b.top),float(b.right),float(b.bottom)};
		}
		return r;
	};
	for (unsigned angle:{90u,270u}) {
		AccelerantHWInterface hw;
		hw.fRotation=angle;
		Desktop desktop{&hw};
		Compositor compositor{&desktop,&hw.back};
		Window front{{50,20,100,80,128,0xff121100}};
		Window behind{{-7,18,187,86,256,0xff540100}};
		Compositor::Layer near(&front),far(&behind);
		compositor.fBandLayerCount=2;
		compositor.fLayers[0]=&near;
		compositor.fLayers[1]=&far;
		const auto& t=hw.fFrameClient.traffic();
		RenderingBuffer reference=hw.back;
		auto panel=hw.front.data;
		auto logical=desktop_view(&hw.back),screen=desktop_view(&hw.front);
		BAutolock owner(hw.fFloatingOverlaysLock);
		assert(owner.IsLocked());
		BRegion background=region({{0,30,19,89}});
		const auto layout=[&](int origin) {
			front.buffer.left=origin;
			near.region=near.opaque=region({{origin,30,origin+99,89}});
			far.region=far.opaque=region({{20,30,origin-1,89},{origin+100,30,179,89}});
		};
		layout(50);
		auto decline=[&] {
			assert(!compositor._TryDesktopLayers(background));
			assert(t.attempted==0 && hw.back.data==reference.data && hw.front.data==panel);
			assert(near.opaque.pieces==1 && far.opaque.pieces==2 && background.pieces==1);
		};
		compositor.fBandHasGlass=true; decline(); compositor.fBandHasGlass=false;
		near.wobble=&near; decline(); near.wobble=nullptr;
		front.direct=true; decline(); front.direct=false;
		behind.buffer.valid=false; decline(); behind.buffer.valid=true;
		behind.buffer.w=140; decline(); behind.buffer.w=187;
		far.shadow=near.region; decline(); far.shadow.MakeEmpty();
		near.shadow=near.region; decline(); near.shadow.MakeEmpty();
		hw.fFlipping=true; decline(); hw.fFlipping=false;
		const auto go=[&](const char* phase,bool mix=false,bool keep=false) {
			compositor._Fill(&reference,background,compositor.fBandColor);
			compositor._Copy(&reference,&behind,far.opaque);
			if (mix) compositor._Blend(&reference,&front,near.opaque,near.alpha);
			else compositor._Copy(&reference,&front,near.opaque);
			const auto before=t;
			const auto start=Clock::now();
			assert(compositor._TryDesktopLayers(background)==!mix);
			if (mix) {
				assert(!background.pieces && !far.opaque.pieces && near.opaque.pieces==1);
				compositor._Blend(&hw.back,&front,near.opaque,near.alpha);
			}
			const auto drawn=Clock::now();
			assert(t.verified==before.verified+!keep && t.layerFrames==t.verified
				&& t.layerAttempts==t.verified && t.verified==t.batches
				&& t.layerPixels==t.verified*180*60 && t.layerInput==t.verified*160*60*4);
			assert(t.keptFrames==before.keptFrames+keep
				&& t.keptPixels==before.keptPixels+keep*180*60 && !t.splitFrames);
			if (keep) assert(t.controls==before.controls && t.issued==before.issued
				&& t.committed==before.committed && t.completed==before.completed);
			DesktopQueue::Receipt out{};
			const Rect area{0,30,180,60};
			assert(hw.fDesktopQueue.presentCompleted(logical,screen,angle,1,{1,true},&area,1,out)
				==DesktopQueue::Transfer::Published);
			const auto finished=Clock::now();
			for (int y=30;y<90;++y) for (int x=0;x<180;++x)
				panel[angle==90?x*H+H-1-y:(W-1-x)*H+y]=reference.data[y*W+x];
			assert(hw.back.data==reference.data && hw.front.data==panel && out.pixels==10800);
			using us=std::chrono::microseconds;
			printf("TL18_LAYERS host angle=%u phase=%s draw_us=%lld cpu_rotate_us=%lld "
				"verified=%u alpha_cpu=%d GPU=NOT_RUN\n",angle,phase,
				(long long)std::chrono::duration_cast<us>(drawn-start).count(),
				(long long)std::chrono::duration_cast<us>(finished-drawn).count(),
				unsigned(t.verified),int(mix));
		};
		go("cold");
		go("repeat",false,true);
		go("repeat_again",false,true);
		// One changed byte in the last active pixel of the pitched
		// foreground must force a fresh packet and readback.
		front.buffer.pixels[69*front.buffer.pitch+99]^=0x80000000u;
		go("edited");
		layout(67); go("move");
		layout(50); go("reverse");
		near.alpha=141;
		far.region=far.opaque=region({{20,30,179,89}});
		go("alpha",true);
		assert(t.completed==5 && t.controls==6 && !t.rejected && !t.failed);
	}
	puts("PASS Compositor -> frame ioctl: 10 verified frames, 4 exact keeps, 36 BLTs, pitched windows, "
		"occlusion, background, alpha CPU, 16 fallback decisions, both rotations, GPU=NOT_RUN");
}
