// SPDX-License-Identifier: MIT
// Stock CPU composition vs. one verified 16-rectangle job and the staged
// Compositor::_DrawBand for everything left over. No direct panel stores.
void tl18FragmentScene(bool missing)
{
	using namespace n150_render;
	constexpr int W=1920,H=1200;
	const auto pixels=[](const BRegion& region) {
		unsigned count=0;
		for (int i=0;i<region.CountRects();++i) {
			const auto r=region.RectAtInt(i);
			count+=(r.right-r.left+1)*(r.bottom-r.top+1);
		}
		return count;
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
		std::vector<uint8> columns;
		for (int phase=0;phase<(missing ? 1:3);++phase) {
			BRegion background;
			background.MakeEmpty();
			near.opaque.MakeEmpty();
			far.opaque.MakeEmpty();
			near.splitOpaque=far.splitOpaque=false;
			compositor.fBandBackground=&background;
			if (phase==2) {
				near.alpha=141;
				near.opaque.Include(clipping_rect{50,30,149,89});
				for (int i=0;i<17;++i)
					far.opaque.Include(clipping_rect{20+i*9,30,23+i*9,89});
			} else {
				for (int i=0;i<20;++i) {
					const int x=50+5*i;
					near.opaque.Include(clipping_rect{x,30,x+(i<8 ? 0:3),89});
				}
				far.opaque.Include(clipping_rect{20,30,48,89});
				far.opaque.Include(clipping_rect{151,30,179,89});
			}
			if (phase==1) {
				// Replace every selected COPY with a FILL. No stale
				// LayerSource or selected flag may cross this transition.
				for (int i=0;i<18;++i)
					background.Include(clipping_rect{320+60*i,30,349+60*i,89});
			} else {
				background.Include(clipping_rect{0,30,15,89});
				if (!phase) background.Include(clipping_rect{17,30,17,89});
			}
			near.region=near.opaque;
			far.region=far.opaque;
			const auto original=background;
			const auto before=hw.back.data;
			const auto prev=t;
			const unsigned payload=(phase==0 ? 123:phase==1 ? 480:76)*60;
			const unsigned cpu=pixels(background)+pixels(far.opaque)
				+(near.alpha==255 ? pixels(near.opaque):0)-payload;
			const unsigned omitted=phase==0 ? 8:phase==1 ? 24:2;

			// A refused submission must retain the original CPU bands.
			hw.fFlipping=true;
			assert(!compositor._TryDesktopLayers(background));
			hw.fFlipping=false;
			assert(t.attempted==prev.attempted && hw.back.data==before && hw.front.data==panel);
			assert(!near.splitOpaque && !far.splitOpaque && compositor.fBandBackground==&background);
			if (!phase) {
				// Reject overlap even when the small background rectangle
				// would be dropped from the packed batch.
				background.Include(clipping_rect{145,40,145,40});
				assert(!compositor._TryDesktopLayers(background));
				background=original;
				near.opaque.Include(clipping_rect{162,30,165,89});
				assert(!compositor._TryDesktopLayers(background));
				near.opaque=near.region;
				assert(t.attempted==prev.attempted && hw.back.data==before && hw.front.data==panel);
			}
			compositor._Fill(&reference,background,compositor.fBandColor);
			compositor._Copy(&reference,&behind,far.opaque);
			if (phase==2) compositor._Blend(&reference,&front,near.opaque,near.alpha);
			else compositor._Copy(&reference,&front,near.opaque);
			// A false return requests CPU bands, including on partial success.
			assert(!compositor._TryDesktopLayers(background));
			assert(t.attempted==prev.attempted+1 && t.issued==prev.issued+1);
			assert(near.opaque==near.region && far.opaque==far.region && background==original);
			if (missing) {
				assert(!t.verified && t.failed==1 && t.rejected==1 && !t.splitFrames);
				assert(!near.splitOpaque && !far.splitOpaque && compositor.fBandBackground==&background);
				assert(hw.back.data==before && hw.front.data==panel);
			} else {
				assert(t.verified==prev.verified+1 && t.layerFrames==t.verified
					&& t.splitFrames==t.verified && t.batches==t.verified && !t.rejected);
				assert(t.splitRects-prev.splitRects==omitted && t.splitPixels-prev.splitPixels==cpu);
				assert(t.layerPixels-prev.layerPixels==payload && t.committed-prev.committed==payload*4);
				assert(t.layerInput-prev.layerInput==(phase==1 ? 0:4*(payload-16*60)));
				assert(near.splitOpaque==(phase==0) && far.splitOpaque==(phase!=1));
				assert(compositor.fBandBackground==&compositor.fCpuBackground);
				assert(pixels(*compositor.fBandBackground)
					+(far.splitOpaque ? pixels(far.cpuOpaque):pixels(far.opaque))
					+(near.alpha==255 ? pixels(near.splitOpaque ? near.cpuOpaque:near.opaque):0)==cpu);
				assert(hw.front.data==panel);
			}
			// Unequal strips straddle every rectangle. Check the original
			// _DrawBand order and the full result, including untouched gaps.
			compositor._DrawBand({0,30,1399,56},columns);
			compositor._DrawBand({0,57,1399,89},columns);
			assert(hw.back.data==reference.data && hw.front.data==panel);
			DesktopQueue::Receipt out{};
			const Rect damage{0,30,1400,60};
			assert(hw.fDesktopQueue.presentCompleted(logical,screen,angle,1,{1,true},&damage,1,out)
				==DesktopQueue::Transfer::Published);
			for (int y=30;y<90;++y) for (int x=0;x<1400;++x)
				panel[angle==90?x*H+H-1-y:(W-1-x)*H+y]=reference.data[y*W+x];
			assert(hw.front.data==panel && out.pixels==84000);
			if (!missing && !phase) {
				// Repeat an actual split job. Existing logical pixels and
				// CPU bands must survive with no new control or fake BLT.
				const auto prior=t;
				assert(near.cpuOpaque.CountRects()>0);
				const auto q=near.cpuOpaque.RectAtInt(0);
				auto& w=front.buffer;
				auto& changed=w.pixels[(q.top-w.top)*w.pitch+q.left-w.left];
				changed^=1;
				near.splitOpaque=far.splitOpaque=false;
				compositor.fBandBackground=&background;
				assert(!compositor._TryDesktopLayers(background));
				assert(t.keptFrames==1 && t.keptPixels==payload);
				assert(t.verified==prior.verified && t.controls==prior.controls
					&& t.splitFrames==prior.splitFrames && t.attempted==prior.attempted);
				assert(near.splitOpaque && far.splitOpaque && hw.back.data==reference.data);
				// A keep skips only the 16 selected rectangles. The
				// changed, omitted pixel still has to reach the panel.
				reference.data[q.top*W+q.left]=changed;
				compositor._DrawBand({0,30,1399,89},columns);
				assert(hw.back.data==reference.data && hw.front.data==panel);
				assert(hw.fDesktopQueue.presentCompleted(logical,screen,angle,1,{1,true},&damage,1,out)
					==DesktopQueue::Transfer::Published);
				panel[angle==90?q.left*H+H-1-q.top:(W-1-q.left)*H+q.top]=changed;
				assert(hw.front.data==panel && out.pixels==84000);
			}
			if (!missing && phase>0)
				assert(t.guardFrames==unsigned(phase) && t.guardBytes>0 && t.clearedBytes>0);
			printf("TL18_FRAGMENTS angle=%u phase=%d verified_px=%u cpu_opaque_px=%u missing=%d GPU=NOT_RUN\n",
				angle,phase,missing ? 0:payload,missing ? cpu+payload:cpu,int(missing));
		}
#ifdef REAL_REGION
		if (!missing) {
			// A region with holes changes its band representation during
			// repeated subtraction. Exercise the pinned clipping library.
			near.alpha=255;
			near.splitOpaque=far.splitOpaque=false;
			near.opaque.Set(clipping_rect{50,20,149,99});
			for (int i=0;i<8;++i)
				near.opaque.Exclude(clipping_rect{54+10*i,21+9*i,78+10*i,24+9*i});
			near.region=near.opaque;
			far.opaque.Set(clipping_rect{20,18,179,103});
			far.opaque.Exclude(&near.opaque);
			far.region=far.opaque;
			BRegion backdrop(BRect(0,18,319,103));
			backdrop.Exclude(&near.opaque);
			backdrop.Exclude(&far.opaque);
			compositor.fBandBackground=&backdrop;
			compositor._Fill(&reference,backdrop,compositor.fBandColor);
			compositor._Copy(&reference,&behind,far.opaque);
			compositor._Copy(&reference,&front,near.opaque);
			auto prev=t;
			assert(!compositor._TryDesktopLayers(backdrop));
			assert(t.verified==prev.verified+1 && t.splitFrames==prev.splitFrames+1);
			assert((t.layerPixels-prev.layerPixels)+(t.splitPixels-prev.splitPixels)==320*86);
			for (int y=18;y<104;y+=11)
				compositor._DrawBand(BRect(0,y,319,std::min(103,y+10)),columns);
			assert(hw.back.data==reference.data && hw.front.data==panel);

			// 257 independent spans are entirely declined. With 256,
			// exactly one frame is admissible and 240 stay on the CPU.
			compositor.fBandLayerCount=0;
			backdrop.MakeEmpty();
			for (int i=0;i<257;++i)
				backdrop.Include(clipping_rect{4*i,112,4*i+2,191});
			compositor.fBandBackground=&backdrop;
			prev=t;
			assert(backdrop.CountRects()==257 && !compositor._TryDesktopLayers(backdrop));
			assert(t.attempted==prev.attempted && hw.back.data==reference.data);
			backdrop.Exclude(backdrop.RectAtInt(256));
			compositor._Fill(&reference,backdrop,compositor.fBandColor);
			assert(backdrop.CountRects()==256 && !compositor._TryDesktopLayers(backdrop));
			assert(t.verified==prev.verified+1 && t.splitRects-prev.splitRects==240);
			assert(t.layerPixels-prev.layerPixels==16*3*80 && t.splitPixels-prev.splitPixels==240*3*80);
			compositor._DrawBand(BRect(0,112,1023,191),columns);
			assert(hw.back.data==reference.data && hw.front.data==panel);
			puts("PASS RenkuOS BRegion subtraction, 8 window holes, 256 accepted, 257 refused");
		}
#endif
	}
	if (missing)
		puts("PASS lost fragment readback, original CPU bands retained for both rotations");
	else {
#ifdef REAL_REGION
		puts("PASS fragmented compositor with RenkuOS BRegion, 10 verified batches on wrapped ioctl");
#else
		puts("PASS fragmented compositor: 6 verified batches, 96 BLTs, CPU remainder, stock bands, two rotations");
#endif
	}
}
