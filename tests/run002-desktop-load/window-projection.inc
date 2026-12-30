// SPDX-License-Identifier: MIT
// Full, resized and relocated opaque windows, including two independent
// pitched sources. Re-render the complete layer in the oracle even when
// the only change is a single byte deep inside a row.
static void projections(unsigned angle)
{
	constexpr unsigned W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT,pitch=W+9;
	std::vector<uint32> front(W*H,17),back(pitch*H,73),expected=back;
	const Surface logical{reinterpret_cast<uint8*>(back.data()),4*back.size(),W,H,4*pitch};
	const Surface panel{reinterpret_cast<uint8*>(front.data()),4*front.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	model={};
	model.audit=true;
	const auto& t=client.traffic();
	unsigned checks=0;
	uint64_t original=0,transferred=0;
	auto repaint=[&](unsigned x,unsigned y,unsigned w,unsigned h,unsigned count) {
		n150_frame_rect boxes[2]{};
		LayerSource borrowed[2]{};
		std::vector<uint8> storage[2];
		for (unsigned i=0;i<count;++i) {
			const auto left=x+w*i/count;
			const auto width=x+w*(i+1)/count-left;
			const auto stride=width*4+5+i;
			storage[i].resize(h*stride+3);
			for (unsigned k=0;k<storage[i].size();++k) storage[i][k]=uint8(k*31+i);
			boxes[i]={left,y,width,h,left,y,0,N150_FRAME_COPY};
			borrowed[i]={storage[i].data()+3,stride};
		}
		auto submit=[&](unsigned rows,bool deferred=false) {
			const auto before=t;
			const auto old=model;
			windowDeferred=deferred;
			assert(client.submit(queue,logical,panel,angle,1,boxes,count,1,borrowed)==!deferred);
			windowDeferred=false;
			if (!deferred) {
				for (unsigned i=0;i<count;++i) for (unsigned j=0;j<h;++j)
					memcpy(expected.data()+(y+j)*pitch+boxes[i].x,
						borrowed[i].pixels+j*borrowed[i].pitch,4*boxes[i].w);
			}
			const unsigned bytes=deferred ? 0:4*w*rows;
			assert(t.verified==before.verified+bool(bytes) && t.completed==model.sequence);
			assert(t.keptFrames==before.keptFrames+(!rows && !deferred));
			assert(t.committed-before.committed==bytes && t.layerInput-before.layerInput==4*w*rows);
			assert(model.upload-old.upload==bytes && model.download-old.download==bytes);
			assert(!t.failed && back==expected);
			assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
			++checks;
		};
		submit(h); // never infer unchanged content after a move or resize
		storage[count-1][3+(h-1)*borrowed[count-1].pitch+4*boxes[count-1].w-1]^=1;
		submit(1);
		original+=uint64_t(w)*h*4;
		transferred+=uint64_t(w)*4;
		submit(0);
		storage[0][3+borrowed[0].pitch]^=0x40;
		back[(y+h-2)*pitch+x+w-1]^=0x80000000;
		expected[(y+h-2)*pitch+x+w-1]^=0x80000000;
		submit(2); // two distant edits, skip the fully compared middle rows
		original+=uint64_t(w)*(h-2)*4;
		transferred+=uint64_t(w)*2*4;
		submit(0); // preserved original geometry after a split submission
		if (count==1 && w==W && h==H) {
			// A large changed region at both ends remains dense even
			// after omitting the middle. Keep one original GPU rectangle.
			for (unsigned j=0;j<h;++j) if (j<400 || j>=800)
				storage[0][3+j*borrowed[0].pitch]^=1;
			submit(h);
		}
		storage[0][3+(h/2)*borrowed[0].pitch]^=1;
		submit(1,true);
		submit(h); // no reuse after a deferred offer
	};
	repaint(0,0,W,H,1);
	repaint(111,70,1663,935,2);
	repaint(41,121,1235,705,1);
	repaint(15,35,960,640,2);
	repaint(0,0,W,H,2);
	assert(checks==36 && t.deferred==5 && t.deferredSparse==5 && t.keptFrames==10);
	// Keep every input byte current on moves and resizes, including
	// disjoint source/destination rectangles and a lost admission.
	const unsigned stride=W*4+5;
	std::vector<uint8> storage(stride*H+3);
	const LayerSource source{storage.data()+3,stride};
	auto move=[&](unsigned x,unsigned y,unsigned w,unsigned h,bool skip=false) {
		const n150_frame_rect box{x,y,w,h,x,y,0,N150_FRAME_COPY};
		const auto before=t;
		for (unsigned j=0;j<h;++j)
			memset(storage.data()+3+stride*j,0x33+checks+j,4*w);
		windowDeferred=skip;
		assert(client.submit(queue,logical,panel,angle,1,&box,1,1,&source)==!skip);
		windowDeferred=false;
		if (!skip) for (unsigned j=0;j<h;++j)
			memcpy(expected.data()+(y+j)*pitch+x,source.pixels+stride*j,4*w);
		assert(!t.failed && back==expected && t.verified==before.verified+!skip);
		assert(t.committed-before.committed==(skip ? 0:4*w*h));
		++checks;
	};
	move(70,50,1663,935);
	move(71,51,1663,935);
	move(69,47,1663,935);
	move(69,47,1665,936);
	move(69,47,1648,923);
	move(0,0,810,1193);
	move(998,1,810,1193);
	move(32,3,1111,761,true);
	move(69,47,1663,935);
	assert(checks==45 && t.deferred==6 && t.deferredSparse==5 && t.keptFrames==10);
	assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
	printf("PROJECT_ROWS angle=%u checks=%u full_B=%llu edited_B=%llu per_direction=1 GPU=NOT_RUN\n",
		angle,checks,(unsigned long long)original,(unsigned long long)transferred);
}

// The two fragments span more than one sixth and less than one third
// of the logical surface. Exercise both horizontal and vertical overlap.
// Stale and inaccessible pixels in the gap must never become sources.
static void splitScroll(unsigned angle)
{
	constexpr unsigned W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT,pitch=983;
	std::vector<uint32> front(W*H,17),back(W*H,73),window(pitch*640);
	for (unsigned i=0;i<window.size();++i) window[i]=i*0x871579bu;
	const Surface logical{reinterpret_cast<uint8*>(back.data()),4*back.size(),W,H,W*4};
	const Surface panel{reinterpret_cast<uint8*>(front.data()),4*front.size(),H,W,H*4};
	const Surface image{reinterpret_cast<uint8*>(window.data()),4*window.size(),960,640,pitch*4};
	model={};
	model.audit=true;
	DesktopQueue queue;
	FrameClient client;
	const auto& t=client.traffic();
	for (unsigned i=0;i<6;++i) {
		const auto up=i%2;
		const unsigned a=up ? 0:1,b=1-a;
		const n150_frame_rect boxes[]={{485+a,a,474,639,485+b,b,0,N150_FRAME_COPY},
			{a,a,479,639,b,b,0,N150_FRAME_COPY}};
		window[1+pitch]^=0x813886u;
		const auto before=window;
		auto expected=before;
		windowDeferred=i==2;
		model.gap=i==5;
		model.gapFromEnd=N150_FRAME_BYTES-1-4*(W*301+482);
		const bool written=!windowDeferred && !model.gap;
		if (written) for (const auto& r:boxes) for (unsigned y=0;y<r.h;++y)
			std::copy_n(before.data()+(r.fromY+y)*pitch+r.fromX,r.w,expected.data()+(r.y+y)*pitch+r.x);
		if (i==1) fullClears=0;
		assert(client.submit(queue,logical,panel,angle,1,boxes,2,1,nullptr,&image)==written);
		windowDeferred=false;
		assert(window==expected && (!i || !fullClears));
	}
	assert(t.windowMoves==4 && t.windowMoveRects==8 && t.deferredSparse==1 && t.failed==1);
	assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
	assert(std::all_of(back.begin(),back.end(),[](auto p){return p==73;}));
	printf("PROJECT_SCROLL angle=%u clipped=6 full_clears_after_first=0 deferred=1 gap_refused=1 GPU=NOT_RUN\n",angle);
}
