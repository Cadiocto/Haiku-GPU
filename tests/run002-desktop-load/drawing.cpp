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
		const bool copy=kind==2 || kind==3;
		const int dx=kind==3 ? 770 : n%3==0 ? 0:23;
		const int dy=kind==3 || n%3==1 ? 0:17;
		const int sign=n%2 ? -1:1;
		const int sx=kind==3 ? 104:510,sy=370;
		const uint32 color=0xff000000u | ((n*103313u+kind*311u)&0xffffff);
		painter.high={uint8(color>>16),uint8(color>>8),uint8(color),255};
		BRegion region;
		region.MakeEmpty();
		Rect damage[16]{};
		unsigned total=0;
		const unsigned w=copy ? 593 : kind==4 ? 1601 : count>1 ? 117:183;
		const unsigned h=copy ? 327 : kind==4 ? 607 : count>1 ? 73:85;
		for (unsigned i=0;i<count;++i) {
			int x=copy ? sx+sign*dx : 7+int(i%4)*441+int(n%17);
			int y=copy ? sy+sign*dy : 5+int(i/4)*340+int(n%13);
			if (kind==3 && sign<0) x=sx;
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
		assert(model.transfers-before.transfers==count*h*(copy ? 2:1));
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
			printf("%u %u %u %u %u %u %u %lld %lld %lld %lld %lld %lld\n",
				angle,kind,n,count,model.transfers-before.transfers,unsigned(model.upload-before.upload),
				unsigned(model.download-before.download),L(locked),L(lockedCpu),L(model.ioctlNs-before.ioctlNs),
				L(model.ioctlCpuNs-before.ioctlCpuNs),L(draw),L(rotate));
			fflush(stdout);
		}
	}
};

// Do not infer success from a good completion count. Damage input-only
// source guards, output, or gaps. A missing write leaves poisoned pixels.
void fault(bool scroll,unsigned issue)
{
	model={};
	model.audit=true;
	Scene s(issue%2 ? 270:90);
	s.run(0,0,false);
	s.run(2,1,false);
	auto& hw=s.hw;
	auto& t=hw.fFrameClient.traffic();
	const unsigned offsets[]={0,4*(8*W+5),4*(8*W+19),4*(8*W+22)+3,
		4*(92*W+201)+3,N150_FRAME_BYTES-1};
	model.drop=issue==6;
	model.gap=!model.drop;
	if (model.gap) model.gapFromEnd=N150_FRAME_BYTES-1-offsets[issue];
	if (scroll) {
		// If corrupt pixels had already been committed when _CopyRect
		// ran, this overlapping scroll would differ from one stock move.
		for (int y=8;y<=92;++y)
			std::memmove(&s.pixels[y*W+19],&s.pixels[y*W+5],183*4);
		s.engine.CopyRect({5,8,187,92},14,0);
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

void audit()
{
	for (bool copy:{false,true})
		for (unsigned issue=0;issue<=6;++issue) fault(copy,issue);
	model={};
	model.audit=true;
	Scene s(90);
	for (unsigned n=0;n<6;++n) {
		s.hw.fRotation=n%2 ? 270:90;
		++s.hw.fDesktopGeneration;
		for (unsigned k:{4,1,3,2,0}) s.run(k,n,false);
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
	fprintf(stderr,"PASS BView staged draw, all scratch bytes, 90/270, 64 mixed, 14 faults, CPU stock scroll, GPU=NOT_RUN\n");
}
}

int main(int argc,char** argv)
{
	if (argc==1) {
		audit();
		return 0;
	}
	assert(argc==2 && !strcmp(argv[1],"pairs"));
	for (unsigned angle:{90,270}) {
		assert(getchar()=='X');
		model={};
		Scene s(angle);
		for (unsigned kind=0;kind<5;++kind) {
			if (kind) assert(getchar()=='X');
			for (unsigned n=0;n<4;++n) s.run(kind,120+n,false);
			for (unsigned n=0;n<120;++n) {
				if (n) assert(getchar()=='X');
				s.run(kind,n,true);
			}
		}
	}
	assert(getchar()==EOF);
}
