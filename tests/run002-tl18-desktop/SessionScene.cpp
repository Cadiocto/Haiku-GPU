// SPDX-License-Identifier: MIT
// Compile the actual staged DrawingEngine and Accelerant methods. This file
// supplies neither the driver nor the clock used to measure elapsed time.
#include "SessionScene.h"
#include "drawing.inc"

#ifdef NDEBUG
#error "SessionScene requires assertions"
#endif

void tl18DesktopScene(unsigned angle)
{
	using namespace n150_render;
	using Clock=std::chrono::steady_clock;
	using U=unsigned long long;
	constexpr int W=1920,H=1200;
	assert(angle==90 || angle==270);
	AccelerantHWInterface hw;
	hw.fRotation=angle;
	Painter painter;
	painter.region.clip={0,0,W-1,H-1};
	DrawingEngine engine{&painter,&hw};
	auto expected=hw.back.data;
	auto panel=hw.front.data;
	auto& queue=hw.fDesktopQueue;
	const auto& t=hw.fFrameClient.traffic();
	const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
	// AS_FILL_RECT and AS_FILL_REGION use the state-based overloads.
	const bool fromView=angle==270;
	const rgb_color color{0x21,0x43,0x65,uint8_t(fromView ? 255:0x87)};
	const uint32_t argb=fromView ? 0xff214365:0x87214365;
	DrawState state{};
	painter.high=color;
	engine.SetDrawState(&state,0,0);
	uint64_t total=0,steps=0,copied=0;
	auto finish=[&](const char* phase,Clock::time_point start,const Rect* area,unsigned count) {
		const auto rendered=Clock::now();
		DesktopQueue::Receipt frame{};
		assert(queue.presentCompleted(logical,front,angle,1,{1,true},area,count,frame)
			==DesktopQueue::Transfer::Published);
		const auto presented=Clock::now();
		++steps;
		uint64_t pixels=0;
		for (unsigned n=0;n<count;++n) {
			const auto r=area[n];
			pixels+=r.width*r.height;
			for (int y=r.y;y<r.y+int(r.height);++y)
				for (int x=r.x;x<r.x+int(r.width);++x)
					panel[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=expected[y*W+x];
		}
		total+=pixels;
		if (strcmp(phase,"fill") && strcmp(phase,"batch")) copied+=pixels;
		assert(frame.pixels==pixels && frame.generation==1);
		assert(hw.back.data==expected && hw.front.data==panel);
		assert(!engine.stock && !painter.stock && !queue.counts().cpuPixels
			&& !queue.traffic().controls && !t.invalid && !t.rejected && !t.failed
			&& !t.unavailable && t.attempted==steps && t.verified==steps && t.issued==steps
			&& t.controls==steps+1 && t.submitted==steps && t.completed==steps
			&& t.generation && t.client && t.source && t.destination && t.source!=t.destination
			&& t.pixels==total && t.committed==total*4
			&& t.uploaded==4*copied && t.downloaded==4*total);
		auto elapsed=[](Clock::time_point from,Clock::time_point to) {
			return std::chrono::duration_cast<std::chrono::microseconds>(to-from).count();
		};
		printf("TL18_DRAW host angle=%u phase=%s gen=%llu client=%llu src=%llu dst=%llu "
			"submit=%llu complete=%llu pixels=%llu draw_us=%llu cpu_rotate_us=%llu "
			"stock=0 cpu_substitute=0 device=NOT_RUN\n",
			angle,phase,U(t.generation),U(t.client),U(t.source),U(t.destination),
			U(t.submitted),U(t.completed),U(pixels),U(elapsed(start,rendered)),
			U(elapsed(rendered,presented)));
	};

	const Rect fill{11,8,183,85};
	for (int y=8;y<93;++y) for (int x=11;x<194;++x) expected[y*W+x]=argb;
	auto start=Clock::now();
	if (fromView) engine.FillRect({11,8,193,92});
	else engine.FillRect({11,8,193,92},color);
	finish("fill",start,&fill,1);

	auto copy=[&](const char* phase,int sx,int sy,int width,int height,int dx,int dy) {
		const auto before=expected;
		for (int y=0;y<height;++y) for (int x=0;x<width;++x)
			expected[(dy+y)*W+dx+x]=before[(sy+y)*W+sx+x];
		const Rect damage{dx,dy,unsigned(width),unsigned(height)};
		const BRect source{float(sx),float(sy),float(sx+width-1),float(sy+height-1)};
		const auto then=Clock::now();
		const auto touched=engine.CopyRect(source,dx-sx,dy-sy);
		assert(touched.left==dx && touched.top==dy && touched.right==dx+width-1
			&& touched.bottom==dy+height-1);
		finish(phase,then,&damage,1);
	};
	copy("copy",11,8,183,85,227,15);

	BRegion region;
	region.pieces=3;
	region.clip={2,32,1919,1199};
	region.spans[0]={2,32,180,69};
	region.spans[1]={1411,32,1888,69};
	region.spans[2]={32,1155,1919,1199};
	Rect batch[3]{};
	for (int i=0;i<region.pieces;++i) {
		const auto r=region.RectAtInt(i);
		batch[i]={r.left,r.top,unsigned(r.right-r.left+1),unsigned(r.bottom-r.top+1)};
		for (int y=r.top;y<=r.bottom;++y) for (int x=r.left;x<=r.right;++x)
			expected[y*W+x]=argb;
	}
	start=Clock::now();
	if (fromView) engine.FillRegion(region);
	else engine.FillRegion(region,color);
	finish("batch",start,batch,3);

	// Input generation and the independent reference are outside draw_us.
	for (int i=0;i<W*H;++i) hw.back.data[i]=expected[i]=0xff000000u|uint32_t(i);
	copy("unique",0,0,1919,1199,1,1);
	copy("reverse",1,1,1919,1199,0,0);
	for (int i:{0,600*W+960,1198*W+1918}) hw.back.data[i]=expected[i]^=0x7f5a6c38;
	copy("three_changes",0,0,1919,1199,1,1);
	copy("up_right",0,1,1919,1199,1,0);
	copy("down_left",1,0,1919,1199,0,1);
	assert(t.fills==1 && t.copies==6 && t.batches==1 && t.verified==8 && engine.dirty==2);
	assert(hw.fFrameClient.latency().count==t.verified);
	FrameLatency samples{};
	assert(!samples.summarize().n);
	samples.add(9999999);
	for (int i=120;i>0;--i) samples.add(i);
	const auto timing=samples.summarize();
	assert(timing.n==120 && timing.p50==60 && timing.p95==114 && timing.p99==119
		&& timing.maximum==120 && samples.totalUs==9999999+7260);
	hw.ReportDesktopTraffic();
	if (fromView) {
		const auto before=hw.back.data;
		auto stock=[&] {
			auto prev=painter.stock;
			engine.FillRect({11,8,193,92});
			engine.FillRegion(region);
			assert(painter.stock==prev+4 && t.attempted==steps && hw.back.data==before);
		};
		state.masked=true; engine.SetDrawState(&state,0,0); stock();
		state={false,true}; engine.SetDrawState(&state,0,0); stock();
		state={}; engine.SetDrawState(&state,0,0);
		painter.high.alpha=254; stock(); painter.high.alpha=255;
		painter.mode=0; stock(); painter.mode=B_OP_COPY;
		painter.pattern=0; stock(); painter.pattern=B_SOLID_HIGH;
		painter.identity=false; stock(); painter.identity=true;
		engine.fHasRendererOffset=true; stock(); engine.fHasRendererOffset=false;
		painter.region.pieces=2; stock(); painter.region.pieces=1;
		painter.region.clip.right=1610;
		const auto prev=painter.stock;
		engine.FillRegion(region);
		assert(painter.stock==prev+3 && t.attempted==steps && hw.back.data==before);
		puts("TL18_VIEW opaque FillRect,FillRegion + nine stock dispatch checks PASS");
	}
}

void tl18DesktopScene()
{
	tl18DesktopScene(90);
	tl18DesktopScene(270);
}

// Break each user/kernel transfer in turn, including partial copies to user
// buffers after execution. Neither logical nor front may be committed.
int tl18CopyFault=0;
void tl18FaultScene()
{
	using namespace n150_render;
	for (int fault=1;fault<=10;++fault) {
		AccelerantHWInterface hw;
		hw.fRotation=90;
		const auto before=hw.back.data,screen=hw.front.data;
		auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
		const n150_frame_rect box{0,0,1919,3,1,1,0,N150_FRAME_COPY};
		tl18CopyFault=fault;
		auto attempt=[&] {
			return hw.fFrameClient.submit(hw.fDesktopQueue,logical,front,90,1,&box,1,1);
		};
		assert(!attempt() && tl18CopyFault==0);
		const auto& t=hw.fFrameClient.traffic();
		assert(!t.verified && !t.committed && !t.completed && t.issued==unsigned(fault>=3));
		const auto controls=t.controls;
		assert(!attempt() && t.controls==controls);
		assert(hw.back.data==before && hw.front.data==screen);
	}
	puts("PASS 10 partial user copies (incl. middle input and output rows), both surfaces intact, no immediate retry or false completion");
}

#include "layers.inc"
#include "fragments.inc"
