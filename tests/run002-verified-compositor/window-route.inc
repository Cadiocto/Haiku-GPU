// SPDX-License-Identifier: MIT
// Staged BView messages through the actual app_server drawing methods.
// The transport is wrapped. No display device or native kernel is involved.
void windowRoute(unsigned angle)
{
	reset();
	Desktop d;
	missing(d,angle);
	d.Optional();
	auto& hw=d.card;
	auto& c=*d.fCompositor.p;
	const auto& t=hw.fFrameClient.traffic();
	n150_run::Scene scene(true);
	Window window(&c,0,0,scene.w,scene.h);
	d.list.top=&window;
	window.card.fWindow=&window;
	auto& b=window.card.fBuffer;
	DrawState state;
	View view;
	view.fFrame=b.Frame();
	view.fDrawState=&state;
	view.fWindow=&window;
	view.clip.Set(view.fFrame);
	window.fVisibleContentRegion=view.clip;
	Painter painter(window.card.DrawingBuffer(),view.clip);
	DrawingEngine engine{&painter,&window.card};
	window.fDrawingEngine=&engine;
	engine.SetDrawState(&state,0,0);
	Link link;
	Owner owner{&link};
	BView api{&window,&owner,&view,&engine};
	std::vector<uint32> pixels(scene.w*scene.h);
	scene.seed(pixels.data());
	for (unsigned y=0;y<scene.h;++y)
		std::copy_n(&pixels[y*scene.w],scene.w,&b.data[y*b.pitch]);
	auto logical=hw.back.data,panel=hw.front.data;
	auto verifyWindow=[&]() {
		assert(!window.card.parallel.held && !c.fLock.held && !hw.parallel.held
			&& !hw.fFloatingOverlaysLock.held && hw.back.data==logical && hw.front.data==panel);
		for (unsigned y=0;y<scene.h;++y) {
			assert(!memcmp(&pixels[y*scene.w],&b.data[y*b.pitch],4*scene.w));
			for (unsigned x=scene.w;x<b.pitch;++x) assert(b.data[y*b.pitch+x]==0x45392149);
		}
	};
	auto publish=[&]() {
		verifyWindow();
		const BRegion damage(c.damage);
		c.damage.MakeEmpty();
		BRegion shown;
		const auto before=t;
		c._Composite(damage,{},&shown);
		assert(shown==damage && !c.damage.CountRects());
		assert(t.layerFrames==before.layerFrames+1 && t.verified==before.verified+1);
		std::vector<Rect> dirty;
		unsigned total=0;
		for (int i=0;i<shown.CountRects();++i) {
			const auto r=shown.RectAtInt(i);
			assert(b.Frame().Contains(shown.RectAt(i)));
			dirty.push_back({r.left,r.top,unsigned(r.right-r.left+1),unsigned(r.bottom-r.top+1)});
			for (int y=r.top;y<=r.bottom;++y) for (int x=r.left;x<=r.right;++x) {
				const auto pixel=pixels[y*scene.w+x];
				logical[y*W+x]=pixel;
				panel[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=pixel;
				++total;
			}
		}
		assert(hw.back.data==logical && t.layerPixels==before.layerPixels+total);
		DesktopQueue::Receipt out{};
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			angle,1,{1,true},dirty.data(),dirty.size(),out)==DesktopQueue::Transfer::Published);
		assert(out.pixels==total && hw.front.data==panel);
	};
	model.audit=true;
	c.damage.Set(view.fFrame);
	publish();
	const auto rect=[](n150_run::Area a){return BRect(a.x,a.y,a.x+a.w-1,a.y+a.h-1);};
	uint64_t total=0;
	for (unsigned i=0;i<16;++i) {
		const auto op=scene.step(i);
		const auto before=t;
		const auto a=op.dst[0];
		if (op.kind==n150_run::Step::Copy) {
			api.CopyBits(rect({op.x,op.y,a.w,a.h}),rect(a));
		} else {
			painter.high=make_color(op.color>>16,op.color>>8,op.color);
			if (op.kind==n150_run::Step::Fill) api.FillRect(rect(a));
			else {
				BRegion region;
				for (const auto& dest:op.dst) region.Include(rect(dest));
				api.FillRegion(&region);
			}
		}
		scene.cpu(pixels.data(),op);
		total+=op.pixels();
		assert(!painter.stock && t.verified==before.verified+1 && t.windowPixels==total);
		assert(t.windowCopies==before.windowCopies+(op.kind==n150_run::Step::Copy));
		assert(t.windowFills==before.windowFills+(op.kind==n150_run::Step::Fill));
		assert(t.windowBatches==before.windowBatches+(op.kind==n150_run::Step::Batch));
		publish();
	}
	assert(t.windowCopies==8 && t.windowFills==4 && t.windowBatches==4 && t.layerFrames==17);
	// Repeated damage can cover the entire window even when BView has
	// redrawn just a ribbon. Prove that the intervening verified window
	// write doesn't discard the compositor's geometry. The first call
	// establishes the full-window layout. The next one must upload only
	// the changed rows. An exact repeat must issue no layer request.
	auto ribbon=[&](uint8 red, unsigned rows) {
		const auto before=t;
		painter.high=make_color(red,22,10);
		api.FillRect({0,235,959,240});
		for (unsigned y=235;y<=240;++y)
			std::fill_n(&pixels[y*scene.w],scene.w,0xff00160au|(unsigned(red)<<16));
		total+=6*scene.w;
		assert(t.windowPixels==total && t.windowFills==before.windowFills+1);
		verifyWindow();
		c.damage.MakeEmpty();
		BRegion shown;
		c._Composite(view.clip,{},&shown);
		printf("WINDOW_ROWS angle=%u changed=%u layer_input_B=%llu kept=%llu\n",angle,rows,
			(unsigned long long)(t.layerInput-before.layerInput),
			(unsigned long long)(t.keptFrames-before.keptFrames));
		assert(shown==view.clip && t.layerInput-before.layerInput==4*scene.w*rows);
		assert(t.layerPixels-before.layerPixels==scene.w*rows);
		assert(t.verified==before.verified+1+(rows!=0) && t.keptFrames==before.keptFrames+(rows==0));
		for (unsigned y=0;y<scene.h;++y)
			std::copy_n(&pixels[y*scene.w],scene.w,&logical[y*W]);
		verifyWindow();
	};
	ribbon(123,640);
	ribbon(71,6);
	ribbon(71,0);
	// A hole in the clip removes both its source and its destination.
	// Use independent per-pixel coverage for the oracle. Large copies
	// exercise full staging, small copies exercise sparse projection.
	auto clipped=[&](int dx,int height,Failure injected) {
		c.damage.MakeEmpty();
		view.clip.Set(b.Frame());
		view.clip.Exclude(BRect(452,0,463,639));
		const int l=dx>0 ? 0:-dx,r=dx>0 ? 959-dx:959;
		const BRect source(l,0,r,height-1);
		const auto input=pixels;
		uint64_t active=0;
		const auto hole=[](int x){return x>=452 && x<=463;};
		for (int y=0;y<height;++y) for (int x=l;x<=r;++x) {
			if (hole(x) || hole(x+dx)) continue;
			pixels[y*scene.w+x+dx]=input[y*scene.w+x];
			++active;
		}
		const auto before=t;
		fault=injected;
		api.CopyBits(source,source.OffsetByCopy(dx,0));
		fault=NoFailure;
		verifyWindow();
		assert(t.attempted==before.attempted+1 && t.windowPixels==total && !t.moveBatches);
		if (injected==NoFailure) {
			assert(t.verified==before.verified+1 && t.windowMoves==before.windowMoves+1);
			assert(t.windowMovePixels==before.windowMovePixels+active
				&& t.windowMoveRects==before.windowMoveRects+3);
			assert(t.uploaded==before.uploaded+4*active && t.committed==before.committed+4*active);
		} else {
			assert(t.rejected==before.rejected+1 && t.verified==before.verified
				&& t.windowMoves==before.windowMoves && t.committed==before.committed);
			if (injected==Deferred)
				assert(t.issued==before.issued && !t.failed && model.open);
			else assert(t.failed==1 && t.issued==before.issued+1 && !model.open);
		}
	};
	clipped(23,640,NoFailure);
	clipped(-23,110,NoFailure);
	clipped(23,110,NoFailure);
	clipped(-23,110,Deferred);
	clipped(23,110,NoFailure);
	clipped(-23,640,LostAfter);
	const auto issued=t.issued;
	assert(hw.fVerifiedDesktop==UINT64_MAX);
	api.FillRect({110,90,280,150});
	assert(painter.stock==1 && t.issued==issued && !model.open);
	printf("WINDOW_ROUTE angle=%u scene_BView=16 scene_layers=17 ribbon_BView=3 moves=%llu rects=%llu "
		"move_pixels=%llu cpu_fallback=3 IOCTL=WRAPPED GPU=NOT_RUN\n",angle,
		(unsigned long long)t.windowMoves,(unsigned long long)t.windowMoveRects,
		(unsigned long long)t.windowMovePixels);
}
