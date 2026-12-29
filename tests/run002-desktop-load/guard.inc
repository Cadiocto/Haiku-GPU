// SPDX-License-Identifier: MIT
// Outside the timed runs. Test matching geometry with one differing byte,
// mode change, mixed client paths and sparse guard corruption after reuse.
void auditGuards()
{
	model={};
	model.audit=true;
	AccelerantHWInterface hw;
	BAutolock owner(hw.fFloatingOverlaysLock);
	WindowBuffer w(0,0,W,H,W+7,0xff121100);
	const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
	const auto panel=hw.front.data;
	auto& client=hw.fFrameClient;
	const auto& t=client.traffic();
	LayerBatch layers{};
	layers.count=N150_FRAME_MAX;
	layers.cpuRects=1;
	layers.cpuPixels=24;
	for (unsigned i=0;i<layers.count;++i) {
		const unsigned x=57*i,y=13*i+1;
		layers.rect[i]={x,y,50,45,x,y,0,N150_FRAME_COPY};
		layers.source[i]={w.PixelAt(x,y),w.BytesPerRow()};
	}
	layers.rect[0]={0,1,50,45,0,0,0xff777777,N150_FRAME_FILL};
	layers.source[0]={};
	const auto send=[&](bool keep=false) {
		const auto prev=t;
		assert(hw.TryDesktopLayers(&hw.back,layers));
		assert(t.verified==prev.verified+!(keep && reuse));
		assert(t.keptFrames==prev.keptFrames+(keep && reuse));
		assert(t.layerFrames==prev.layerFrames+!(keep && reuse));
		assert(t.splitFrames==prev.splitFrames+!(keep && reuse));
		assert(hw.front.data==panel);
		for (const auto& r:layers.rect) {
			for (unsigned y=r.y;y<r.y+r.h;++y) for (unsigned x=r.x;x<r.x+r.w;++x) {
				const auto pixel=r.op==N150_FRAME_FILL ? r.color:w.pixels[y*w.pitch+x];
				assert(hw.back.data[y*W+x]==pixel);
			}
		}
	};
	send();
	send(true);
	send(true);
	// The last COPY byte changes at a different stride than the destination.
	const auto& last=layers.rect[15];
	w.pixels[(last.y+last.h-1)*w.pitch+last.x+last.w-1]^=0x80000000;
	send();
	assert(t.guardFrames==unsigned(reuse));
	hw.back.data[45*W+49]^=0x80000000; // last FILL byte
	send();
	++hw.fDesktopGeneration;
	send(); // no reuse across a generation boundary
	send(true);
	auto guards=t.guardFrames;
	auto blt=[&](bool dense) {
		const n150_frame_rect box=dense ? n150_frame_rect{0,0,W,H,0,0,0,N150_FRAME_COPY}
			:n150_frame_rect{13,11,422,238,425,453,0,N150_FRAME_COPY};
		const LayerSource src{w.PixelAt(0,0),w.BytesPerRow()};
		assert(client.submit(hw.fDesktopQueue,logical,front,90,hw.fDesktopGeneration,&box,1,2,
			dense ? &src:nullptr));
		assert(t.guardFrames==guards);
	};
	blt(false);
	send();
	guards+=reuse; // both scratch images restored after this small shifted COPY
	assert(t.guardFrames==guards);
	blt(true);
	send();
	assert(t.guardFrames==guards);
	model.gap=true;
	w.pixels[last.y*w.pitch+last.x]^=1;
	const auto before=hw.back.data;
	const auto tx=t;
	assert(!hw.TryDesktopLayers(&hw.back,layers));
	assert(t.failed==1 && t.verified==tx.verified && t.guardFrames==tx.guardFrames);
	assert(model.sequence==tx.issued+1 && !model.open && model.opens==1 && model.closes==1);
	assert(!hw.TryDesktopLayers(&hw.back,layers));
	assert(hw.back.data==before && hw.front.data==panel && t.issued==tx.issued+1);
	fprintf(stderr,"PASS guarded scratch, mixed mode, final-byte mismatch, generation, "
		"gap failure after sparse preparation, GPU=NOT_RUN\n");
}

// Unordered fragments, two adjacent clips on one band and a second
// window with a different pitch. The first rectangle owns neither
// vertical extreme. Failed verification must preserve both surfaces.
void auditClips()
{
	constexpr unsigned first=(7*W+11)*4;
	constexpr unsigned last=(1118*W+1851)*4-1;
	for (unsigned at:{0u,first-1,first,first+4*123,4u*(W*230+450),
			4u*(W*400+110),4u*(W*417+580)+1,4u*(W*635+110),last,last+1,
			N150_FRAME_BYTES-1u,unsigned(N150_FRAME_BYTES)}) {
		model={};
		model.audit=true;
		AccelerantHWInterface hw;
		hw.fRotation=at%2 ? 270:90;
		BAutolock owner(hw.fFloatingOverlaysLock);
		WindowBuffer a(0,0,W,H,W+7,0xfe011200),b(0,0,W,H,W+11,0xf79a4300);
		const auto panel=hw.front.data;
		auto logical=hw.back.data;
		auto& t=hw.fFrameClient.traffic();
		LayerBatch layers{};
		auto add=[&](WindowBuffer& win,unsigned x,unsigned y,unsigned w,unsigned h) {
			const auto i=layers.count++;
			layers.rect[i]={x,y,w,h,x,y,0,N150_FRAME_COPY};
			layers.source[i]={win.PixelAt(x,y),win.BytesPerRow()};
			for (unsigned row=y;row<y+h;++row)
				std::copy_n(&win.pixels[row*win.pitch+x],w,&logical[row*W+x]);
		};
		add(a,110,400,251,235);
		add(b,1670,1007,181,112);
		add(a,11,7,123,73);
		add(b,134,7,79,73);
		add(a,361,401,67,113);
		add(b,677,407,83,27);
		assert(hw.TryDesktopLayers(&hw.back,layers));
		assert(hw.back.data==logical && hw.front.data==panel);
		// An unrelated painter changed the last active logical byte.
		hw.back.data[last/4]^=0x80000000;
		assert(hw.TryDesktopLayers(&hw.back,layers));
		assert(hw.back.data==logical && hw.front.data==panel && t.verified==2);
		assert(t.guardFrames==unsigned(reuse));
		// Force a new snapshot without changing the geometry.
		b.pixels[1118*b.pitch+1850]^=0x01000000;
		model.drop=at==N150_FRAME_BYTES;
		model.gap=!model.drop;
		if (model.gap) model.gapFromEnd=N150_FRAME_BYTES-1-at;
		assert(!hw.TryDesktopLayers(&hw.back,layers));
		assert(!hw.TryDesktopLayers(&hw.back,layers));
		assert(t.failed==1 && t.verified==2 && t.issued==3 && !model.open && model.closes==1);
		assert(hw.back.data==logical && hw.front.data==panel);
	}
	fprintf(stderr,"PASS mixed COPY bounds, touching bands, holes, external repaint, "
		"11 corruptions and one lost download, GPU=NOT_RUN\n");
}
