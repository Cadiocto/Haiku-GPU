// SPDX-License-Identifier: MIT
// Staged BView-facing DrawingEngine and Accelerant methods. Lock, painter,
// command transport and scanout are host fixtures. No waited time or GPU.
#include "model.h"
#include <cassert>
#include <time.h>
static int64_t cpu()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
static Timer::time_point start;
static int64_t locked,lockedCpu;
static void startLock() { start=Timer::now(); lockedCpu=cpu(); }
static void endLock() { lockedCpu=cpu()-lockedCpu; locked=elapsed(start); }
#ifdef N150_SCROLL_CLOCK
static int64_t prepare,prepareCpu;
void measurePreparation(Timer::time_point entry,int64_t entryCpu)
{
	prepare=std::chrono::duration_cast<std::chrono::nanoseconds>(entry-start).count();
	prepareCpu=entryCpu-lockedCpu;
}
#endif
#include "drawing.inc"

namespace {
using namespace n150_render;
constexpr int W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT;

struct Scene {
	AccelerantHWInterface hw;
	Painter painter;
	DrawingEngine engine{&painter,&hw};
	std::vector<uint32> pixels=hw.back.data,screen=hw.front.data;
	DrawState state{};

	explicit Scene(unsigned angle)
	{
		hw.fRotation=angle;
		painter.region=BRegion(painter.Bounds());
		engine.SetDrawState(&state,0,0);
		for (unsigned i=0;i<pixels.size();++i)
			pixels[i]=hw.back.data[i]=i*0x7d068237u;
	}

	void run(unsigned kind,unsigned n,bool timed)
	{
		const auto& t=hw.fFrameClient.traffic();
		const auto before=model;
		const unsigned angle=hw.fRotation;
		const unsigned count=kind==1 ? 16:1;
		const bool copy=kind==2 || kind==3 || kind>=5;
		const int sign=n%2 ? -1:1;
		struct Shape { unsigned w,h; int x,y,dx,dy; };
		const Shape shapes[]={
			{183,85,0,0,0,0},
			{117,73,0,0,0,0},
			{593,327,510,370,n%3==0 ? 0:23,n%3==1 ? 0:17},
			{593,327,104,370,770,0},
			{1601,607,0,0,0,0},
			{W,1183,0,sign>0 ? 0:17,0,17},
			{1697,1011,101,75,23,31},
			{811,551,13,370,969,0}
		};
		assert(kind<sizeof(shapes)/sizeof(*shapes));
		const auto [w,h,sx,sy,dx,dy]=shapes[kind];
		const uint32 color=0xff000000u | ((n*103313u+kind*311u)&0xffffff);
		painter.high={uint8(color>>16),uint8(color>>8),uint8(color),255};
		BRegion region;
		region.MakeEmpty();
		Rect damage[16]{};
		unsigned total=0;
		for (unsigned i=0;i<count;++i) {
			int x=copy ? sx+sign*dx : 7+int(i%4)*441+int(n%17);
			int y=copy ? sy+sign*dy : 5+int(i/4)*340+int(n%13);
			if ((kind==3 || kind==7) && sign<0) x=sx;
			damage[i]={x,y,w,h};
			region.Include({x,y,x+int(w)-1,y+int(h)-1});
			total+=w*h;
			// Snapshot each COPY independently of move direction, including
			// diagonal overlap and an unrelated external source repaint.
			if (copy) {
				const int source=x-sign*dx;
				const auto change=(sy+int(n%h))*W+source+int(n%w);
				hw.back.data[change]=pixels[change]^=0x80000081u;
				std::vector<uint32> saved(w*h);
				for (unsigned row=0;row<h;++row)
					std::copy_n(&pixels[(sy+row)*W+source],w,&saved[row*w]);
				for (unsigned row=0;row<h;++row)
					std::copy_n(&saved[row*w],w,&pixels[(y+row)*W+x]);
			} else for (unsigned row=0;row<h;++row)
				std::fill_n(&pixels[(y+row)*W+x],w,color);
		}
		const auto& a=damage[0];
		const int source=a.x-sign*dx;
		region.clip={float(a.x),float(a.y),float(region.spans[count-1].right),
			float(region.spans[count-1].bottom)};
		locked=lockedCpu=0;
		const auto begin=Timer::now();
		if (copy) {
			const auto dst=engine.CopyRect({float(source),float(sy),float(source+w-1),
				float(sy+h-1)},sign*dx,sign*dy);
			assert(dst.left==a.x && dst.top==a.y && dst.right==a.x+w-1 && dst.bottom==a.y+h-1);
		} else if (count>1) engine.FillRegion(region);
		else engine.FillRect(region.clip);
		const auto draw=elapsed(begin);
		assert(!hw.fFloatingOverlaysLock.held && !engine.stock && !painter.stock);
		assert(model.sequence==before.sequence+1 && t.verified==model.sequence);
		assert(!t.rejected && !t.failed && !t.keptFrames && !t.layerFrames);
		assert(model.blits-before.blits==count && model.download-before.download==4*total);
		assert(model.upload-before.upload==(copy ? 4*total:0));
		assert(model.transfers-before.transfers==count*(w==W ? 1:h)*(copy ? 2:1));
		assert(hw.front.data==screen && hw.back.data==pixels);
		DesktopQueue::Receipt frame{};
		const auto present=Timer::now();
		const auto generation=hw.fDesktopGeneration;
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			angle,generation,{generation,true},damage,count,frame)==DesktopQueue::Transfer::Published);
		const auto rotate=elapsed(present);
		assert(frame.pixels==total && frame.generation==generation);
		for (unsigned i=0;i<count;++i) {
			const auto r=damage[i];
			for (int y=r.y;y<r.y+int(h);++y) for (int x=r.x;x<r.x+int(w);++x)
				screen[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=pixels[y*W+x];
		}
		assert(hw.back.data==pixels && hw.front.data==screen);
		if (timed) {
			using L=long long;
			printf("%u %u %u %u %u %u %u %lld %lld %lld %lld %lld %lld",
				angle,kind,n,count,model.transfers-before.transfers,unsigned(model.upload-before.upload),
				unsigned(model.download-before.download),L(locked),L(lockedCpu),L(model.ioctlNs-before.ioctlNs),
				L(model.ioctlCpuNs-before.ioctlCpuNs),L(draw),L(rotate));
#ifdef N150_SCROLL_CLOCK
			printf(" %lld %lld",L(prepare),L(prepareCpu));
#endif
			putchar('\n');
			fflush(stdout);
		}
	}
};

// Do not infer success from a good completion count. Damage input-only
// source guards, output, or gaps. A missing write leaves poisoned pixels.
void fault(bool scroll,unsigned issue,bool dense=false)
{
	model={};
	model.audit=true;
	Scene s(issue%2 ? 270:90);
	s.run(0,0,false);
	s.run(dense && issue%2 ? 6:2,1,false);
	auto& hw=s.hw;
	auto& t=hw.fFrameClient.traffic();
	const unsigned w=dense ? 1663:183,h=dense ? 997:85;
	const unsigned offsets[]={0,4*(8*W+5),4*(8*W+19),4*(8*W+22)+3,
		4*((8+h-1)*W+19+w-1)+3,N150_FRAME_BYTES-1};
	model.drop=issue==6;
	model.gap=!model.drop;
	if (model.gap) model.gapFromEnd=N150_FRAME_BYTES-1-offsets[issue];
	if (scroll) {
		// If corrupt pixels had already been committed when _CopyRect
		// ran, this overlapping scroll would differ from one stock move.
		for (unsigned y=8;y<8+h;++y)
			std::memmove(&s.pixels[y*W+19],&s.pixels[y*W+5],w*4);
		s.engine.CopyRect({5,8,float(5+w-1),float(8+h-1)},14,0);
		assert(s.engine.stock==1);
	} else {
		s.painter.high={0xff,0xff,0xff,0xff};
		s.engine.FillRect({19,8,201,92});
		assert(s.painter.stock==1);
	}
	assert(t.verified==2 && t.failed==1 && t.issued==3 && !model.open && model.closes==1);
	assert(hw.back.data==s.pixels && hw.front.data==s.screen);
	s.engine.FillRect({19,8,201,92});
	assert(s.painter.stock==(scroll ? 1u:2u) && t.issued==3 && model.opens==1);
	assert(hw.back.data==s.pixels && hw.front.data==s.screen);
}

// A batch with two moving sources can straddle another rectangle or
// share input. Vary order, width, colour, screen edges and the two
// preparation thresholds. Always derive expected writes from one snapshot.
void mixed(Scene& s)
{
	auto& hw=s.hw;
	auto& client=hw.fFrameClient;
	const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
	const auto& t=client.traffic();
	uint32 seed=150133;
	auto next=[&]() { return seed=1664525u*seed+1013904223u; };
	for (unsigned n=0;n<64;++n) {
		n150_frame_rect rect[16]{};
		unsigned count=1+n%16;
		for (unsigned i=0;i<count;++i) {
			auto& r=rect[i];
			r.w=1+next()%119;
			r.h=1+next()%100;
			r.x=120*(count-i-1);
			r.y=next()%(H-r.h+1);
			if (n%3 && i%4!=3) {
				r.op=N150_FRAME_COPY;
				r.fromX=i%2 ? 0:W-r.w;
				r.fromY=i%2 ? 0:H-r.h;
			} else {
				r.op=N150_FRAME_FILL;
				r.color=next();
			}
		}
		if (n%16<6) {
			count=1;
			const unsigned h=199+n%3;
			if (n%16<3) rect[0]={0,H-h,W,h,0,H-h-1,0,N150_FRAME_COPY};
			else rect[0]={0,0,W,h+200,0,0,next(),N150_FRAME_FILL};
		}
		const auto before=s.pixels;
		for (unsigned i=0;i<count;++i) {
			const auto& r=rect[i];
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x)
				s.pixels[(r.y+y)*W+r.x+x]=r.op==N150_FRAME_FILL ? r.color:
					before[(r.fromY+y)*W+r.fromX+x];
		}
		const auto seq=t.verified;
		assert(client.submit(hw.fDesktopQueue,logical,front,hw.fRotation,hw.fDesktopGeneration,
			rect,count,1));
		assert(t.verified==seq+1 && s.pixels==hw.back.data && s.screen==hw.front.data);
	}
	const n150_frame_rect overlap[]={{3,0,20,24,0,0,0,N150_FRAME_COPY},
		{22,23,10,50,0,0,0xff123456,N150_FRAME_FILL}};
	const auto issued=t.issued;
	assert(!client.submit(hw.fDesktopQueue,logical,front,hw.fRotation,hw.fDesktopGeneration,
		overlap,2,1));
	assert(t.issued==issued && t.invalid==1 && s.pixels==hw.back.data && s.screen==hw.front.data);
}

// Odd input alignment and stride. Check padding, edges, identity,
// threshold neighbours and both signs of diagonal overlap from a
// separate immutable snapshot. The service audits the full wire buffers.
void densePadded()
{
	model={};
	model.audit=true;
	FrameClient client;
	DesktopQueue queue;
	constexpr unsigned pitch=W*4+13;
	std::vector<uint8_t> pixels(H*pitch+16),panel(N150_FRAME_BYTES,0x55);
	uint32 seed=150136;
	auto next=[&]() { return seed=1664525u*seed+1013904223u; };
	for (auto& pixel:pixels) pixel=uint8_t(next()>>24);
	const auto originalPanel=panel;
	const Surface logical{pixels.data()+3,pixels.size()-3,W,H,pitch};
	const Surface front{panel.data(),panel.size(),H,W,4*H};
	for (unsigned n=0;n<40;++n) {
		unsigned w=1575+next()%342,h=947+next()%252;
		unsigned sx=next()%(W-w+1),sy=next()%(H-h+1);
		unsigned x=next()%(W-w+1),y=next()%(H-h+1);
		if (n<3) {
			w=W;
			h=600+n;
			sx=x=sy=0;
			y=1;
		} else if (n==3) {
			w=W; h=H; sx=x=sy=y=0;
		} else if (n%4==0) {
			sx=W-w; sy=0; x=0; y=H-h;
		} else if (n%4==1) {
			sx=0; sy=H-h; x=W-w; y=0;
		}
		logical.pixels[sy*pitch+4*sx]^=0x9d;
		auto expected=pixels;
		for (unsigned k=0;k<h;++k)
			memcpy(expected.data()+3+(y+k)*pitch+4*x,logical.pixels+(sy+k)*pitch+4*sx,w*4);
		const n150_frame_rect rect{x,y,w,h,sx,sy,0,N150_FRAME_COPY};
		assert(client.submit(queue,logical,front,n%2 ? 270:90,n+1,&rect,1,1));
		assert(client.traffic().verified==n+1 && pixels==expected && panel==originalPanel);
	}
}

void audit()
{
	densePadded();
	for (unsigned issue=0;issue<=6;++issue) fault(true,issue,true);
	for (bool copy:{false,true})
		for (unsigned issue=0;issue<=6;++issue) fault(copy,issue);
	model={};
	model.audit=true;
	Scene s(90);
	for (unsigned n=0;n<6;++n) {
		s.hw.fRotation=n%2 ? 270:90;
		++s.hw.fDesktopGeneration;
		for (unsigned k:{4,1,3,2,0,5,6,7}) s.run(k,n,false);
	}
	mixed(s);
	auto& hw=s.hw;
	const auto seq=model.sequence;
	s.state.masked=true;
	s.engine.SetDrawState(&s.state,0,0);
	s.engine.FillRect({0,0,111,111});
	s.state.masked=false;
	s.engine.SetDrawState(&s.state,0,0);
	hw.fFloatingOverlaysLock.fail=true;
	s.engine.FillRect({0,0,111,111});
	hw.fFloatingOverlaysLock.fail=false;
	hw.fFlipping=true;
	s.engine.FillRect({0,0,111,111});
	hw.fFlipping=false;
	assert(s.painter.stock==3 && seq==model.sequence);
	assert(hw.back.data==s.pixels && hw.front.data==s.screen);
	fprintf(stderr,"PASS BView staged draw, all scratch bytes, 90/270, 64 mixed, 40 padded, 21 faults, CPU stock scroll, GPU=NOT_RUN\n");
}
}

int main(int argc,char** argv)
{
	if (argc==1) {
		audit();
		return 0;
	}
	assert(argc==2 && (!strcmp(argv[1],"pairs") || !strcmp(argv[1],"scroll")));
	const bool scroll=!strcmp(argv[1],"scroll");
	for (unsigned angle:{90,270}) {
		assert(getchar()=='X');
		model={};
		Scene s(angle);
		for (unsigned i=0;i<(scroll ? 4u:5u);++i) {
			const unsigned kind=scroll ? (i ? i+4:2):i;
			if (i) assert(getchar()=='X');
			for (unsigned n=0;n<4;++n) s.run(kind,120+n,false);
			for (unsigned n=0;n<(scroll ? 60u:120u);++n) {
				if (n) assert(getchar()=='X');
				// With AB/BA the first process otherwise owns the previous
				// sample's hot cache. Give both the same preceding frame.
				if (scroll) s.run(kind,120+n,false);
				s.run(kind,n,true);
			}
		}
	}
	assert(getchar()==EOF);
}
