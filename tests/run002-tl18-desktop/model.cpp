// SPDX-License-Identifier: MIT
// Transport and device fixture ONLY. The integrated driver replaces these
// wrappers and links SessionScene.cpp without this file.
#include "N150FrameClient.h"
#include "RenderAbi.h"
#include "SessionScene.h"
#include <cassert>
#include <cstdlib>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <vector>

namespace {
enum class Fault { None, NoPeer, StaleNoPeer, FalseNoPeer, Deferred, BadEcho, Partial, OldCount, Absent, Offline, Alias, OldPair, OldClient, OldGeneration,
	Lost, Late, Future, NoVerify, OtherOp, OtherInput, Missing, OtherPixel, Gap, BadLast };
Fault fault;
bool live;
uint64_t opens,closes,seq,client;
constexpr int fd=81;
constexpr unsigned W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT;
}

extern "C" int __wrap_open(const char* name,int mode,...)
{
	assert(!live && strcmp(name,RENKU_N150_RENDER_DEVICE)==0 && mode==O_RDWR);
	if (fault==Fault::Absent) return -1;
	live=true;
	++opens;
	client=1000+opens;
	seq=0;
	return fd;
}
extern "C" int __wrap_close(int file)
{
	assert(live && file==fd);
	live=false;
	++closes;
	return 0;
}
extern "C" int __wrap_ioctl(int file,unsigned long code,...)
{
	assert(live && file==fd && code==N150_FRAME_CONTROL);
	va_list args;
	va_start(args,code);
	auto& cmd=*va_arg(args,n150_frame_command*);
	assert(va_arg(args,size_t)==sizeof(cmd));
	va_end(args);
	assert(cmd.version==N150_FRAME_VERSION);
	if (cmd.operation==N150_FRAME_ACQUIRE) {
		n150_frame_command clean{};
		clean.version=N150_FRAME_VERSION;
		clean.operation=N150_FRAME_ACQUIRE;
		assert(!memcmp(&clean,&cmd,sizeof(clean)));
		if (fault==Fault::Offline) return -1;
		cmd.client=client;
		cmd.generation=71;
		cmd.source=331;
		cmd.destination=fault==Fault::Alias ? 331:332;
		return 0;
	}
	if (cmd.operation==N150_FRAME_VCS_IDR || cmd.operation==N150_FRAME_VCS_IP
		|| cmd.operation==N150_FRAME_RCS_DRAW || cmd.operation==N150_FRAME_FINISH
		|| cmd.operation==N150_FRAME_HEVC_MAIN || cmd.operation==N150_FRAME_HEVC_MAIN10) {
		n150_frame_command expected{};
		expected.version=N150_FRAME_VERSION;
		expected.operation=cmd.operation;
		expected.client=client;
		expected.generation=71;
		expected.source=331;
		expected.destination=332;
		expected.completed=seq;
		assert(!memcmp(&expected,&cmd,sizeof(cmd)));
		if (fault==Fault::NoPeer || fault==Fault::StaleNoPeer || fault==Fault::FalseNoPeer) {
			cmd.operation=N150_FRAME_NOT_STARTED;
			if (fault==Fault::StaleNoPeer) ++cmd.completed;
			if (fault==Fault::FalseNoPeer) cmd.verified=1;
			return 0;
		}
		if (fault==Fault::Lost) return -1;
		cmd.verified=fault==Fault::NoVerify ? 0:1;
		if (fault==Fault::OldClient) ++cmd.client;
		if (fault==Fault::Late) ++cmd.completed;
		if (fault==Fault::Gap) cmd.rect[15].op=1;
		return 0;
	}
	assert(cmd.operation==N150_FRAME_REGIONS && cmd.count && cmd.count<=16 && !cmd.verified);
	assert(cmd.generation==71 && cmd.client==client && cmd.source==331 && cmd.destination==332);
	assert(cmd.completed==seq && cmd.submitted==seq+1);
	assert(cmd.input && cmd.output && cmd.input!=cmd.output);
	if (fault==Fault::Deferred || fault==Fault::BadEcho || fault==Fault::Partial
		|| fault==Fault::OldCount) {
		cmd.operation=N150_FRAME_DEFERRED;
		if (fault!=Fault::Partial) cmd.submitted=0;
		if (fault==Fault::BadEcho) ++cmd.rect[0].color;
		if (fault==Fault::OldCount) ++cmd.completed;
		return 0;
	}
	++seq;
	const auto* src=reinterpret_cast<const uint8_t*>(cmd.input);
	auto* dst=reinterpret_cast<uint8_t*>(cmd.output);
	if (fault!=Fault::Missing) {
		// Gaps must be untouched by the sparse return path.
		for (unsigned i=0;i<cmd.count;++i) {
			const auto r=cmd.rect[i];
			assert(r.w && r.h && r.x+r.w<=W && r.y+r.h<=H);
			assert(r.op==N150_FRAME_FILL || r.op==N150_FRAME_COPY);
			assert(r.fromX+r.w<=W && r.fromY+r.h<=H);
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
				const auto* pix=r.op==N150_FRAME_COPY ? src+4*((r.fromY+y)*W+r.fromX+x):
					reinterpret_cast<const uint8_t*>(&r.color);
				memcpy(dst+4*((r.y+y)*W+r.x+x),pix,4);
			}
		}
	}
	cmd.completed=seq;
	cmd.verified=1;
	switch (fault) {
		case Fault::OldPair: --cmd.source; break;
		case Fault::OldClient: --cmd.client; break;
		case Fault::OldGeneration: --cmd.generation; break;
		case Fault::Lost: return -1;
		case Fault::Late: --cmd.completed; break;
		case Fault::Future: ++cmd.completed; break;
		case Fault::NoVerify: cmd.verified=0; break;
		case Fault::OtherOp: cmd.rect[1].color^=1; break;
		case Fault::OtherInput: cmd.input=cmd.output; break;
		case Fault::OtherPixel: dst[4*(W+1)]^=1; break;
		case Fault::Gap: dst[0]^=1; break;
		case Fault::BadLast: dst[N150_FRAME_BYTES-1]^=1; break;
		default: break;
	}
	return 0;
}

#ifdef REAL_REGION
int main()
{
	tl18FragmentScene(false);
	fault=Fault::Missing;
	tl18FragmentScene(true);
	assert(!live && opens==4 && closes==opens);
}
#else
static void testTransfers()
{
	using namespace n150_render;
	const unsigned stride=W+13;
	std::vector<uint32_t> back(H*stride,0xdeadbeef),panel(H*W,0xaabbddee);
	for (unsigned y=0;y<H;++y)
		for (unsigned x=0;x<W;++x) back[y*stride+x]=0xff000000u+y*W+x;
	const Surface logical{reinterpret_cast<uint8_t*>(back.data()),back.size()*4,W,H,stride*4};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),panel.size()*4,H,W,H*4};
	auto before=back,screen=panel;
	DesktopQueue queue;
	fault=Fault::None;
	{
		FrameClient frame;
		auto blt=[&](int dx,int dy) {
			const auto w=W-unsigned(abs(dx)),h=H-unsigned(abs(dy));
			const auto x=dx>0?unsigned(dx):0,y=dy>0?unsigned(dy):0;
			const auto sx=dx<0?unsigned(-dx):0,sy=dy<0?unsigned(-dy):0;
			n150_frame_rect box{x,y,w,h,sx,sy,0,N150_FRAME_COPY};
			assert(frame.submit(queue,logical,front,90,4,&box,1,1));
			const auto old=before;
			for (unsigned i=0;i<h;++i)
				memcpy(before.data()+(y+i)*stride+x,old.data()+(sy+i)*stride+sx,w*4);
			assert(back==before && panel==screen);
			DesktopQueue::Receipt out{};
			Rect area{int32_t(x),int32_t(y),w,h};
			assert(queue.presentCompleted(logical,front,90,4,{4,true},&area,1,out)
				==DesktopQueue::Transfer::Published);
			for (unsigned i=y;i<y+h;++i) for (unsigned j=x;j<x+w;++j)
				screen[j*H+H-1-i]=before[i*stride+j];
			assert(panel==screen && out.pixels==w*h);
		};
		blt(9,0); blt(-9,0); blt(0,-5); blt(0,5);
		n150_frame_rect copy{0,0,W,H,0,0,0,N150_FRAME_COPY};
		auto shortBuffer=logical;
		shortBuffer.bytes=(H-1)*logical.pitch+4*W-1;
		assert(!frame.submit(queue,shortBuffer,front,90,5,&copy,1,1));
		auto altered=logical; altered.pitch-=4;
		assert(!frame.submit(queue,altered,front,90,4,&copy,1,1));
		const LayerSource missing{nullptr,logical.pitch};
		assert(!frame.submit(queue,logical,front,90,4,&copy,1,1,&missing));
		const LayerSource shortRow{logical.pixels,4*W-1};
		assert(!frame.submit(queue,logical,front,90,4,&copy,1,1,&shortRow));
		const LayerSource shifted{logical.pixels,logical.pitch};
		--copy.w; ++copy.fromX;
		assert(!frame.submit(queue,logical,front,90,4,&copy,1,1,&shifted));
		assert(frame.traffic().verified==4 && frame.traffic().invalid==5);
		assert(back==before && panel==screen);
	}
	for (auto mode:{Fault::Deferred,Fault::BadEcho,Fault::Partial,Fault::OldCount}) {
		FrameClient frame;
		n150_frame_rect box{7,9,16,27,0,0,0x33aabbcc,N150_FRAME_FILL};
		const auto opened=opens;
		const auto draw=[&]{ return frame.submit(queue,logical,front,90,4,&box,1,1); };
		fault=Fault::None;
		assert(draw());
		before=back;
		++box.color;
		fault=mode;
		assert(!draw() && seq==1 && back==before && panel==screen);
		fault=Fault::None;
		const auto& t=frame.traffic();
		if (mode==Fault::Deferred) {
			assert(!t.failed && t.unavailable==1 && t.verified==1 && t.issued==1 && t.submitted==1);
			// A fresh CPU repaint may have changed the previous source.
			box={3,4,12,25,11,101,0,N150_FRAME_COPY};
			back[101*stride+11]=before[101*stride+11]=0xffcc88aa;
			assert(draw() && t.verified==2 && t.completed==2 && t.issued==2);
			for (unsigned y=0;y<25;++y)
				memcpy(before.data()+(4+y)*stride+3,back.data()+(101+y)*stride+11,48);
			assert(back==before && panel==screen);
		} else assert(t.failed==1 && !draw() && seq==1);
		assert(opens==opened+1);
	}
	{
		// A large overlapping scroll follows a clean sparse request. A
		// DEFERRED reply leaves both scratch images dirty. A fresh request
		// must account for the CPU repaint and must not replay old pixels.
		FrameClient frame;
		n150_frame_rect box{7,9,16,27,0,0,0x33aabbcc,N150_FRAME_FILL};
		auto draw=[&]{ return frame.submit(queue,logical,front,90,4,&box,1,1); };
		fault=Fault::None;
		assert(draw());
		box={3,17,W-4,H-18,1,0,0,N150_FRAME_COPY};
		before=back;
		fault=Fault::Deferred;
		assert(!draw() && seq==1 && back==before && panel==screen);
		const auto& t=frame.traffic();
		assert(t.unavailable==1 && !t.failed && t.verified==1 && t.issued==1);
		fault=Fault::None;
		back[1]^=0x880000fe;
		back[(H-19)*stride+W-4]^=0x0123abcd;
		before=back;
		for (unsigned y=0;y<box.h;++y)
			memcpy(before.data()+(box.y+y)*stride+box.x,back.data()+y*stride+box.fromX,4*box.w);
		assert(draw() && t.verified==2 && t.completed==2 && t.issued==2);
		assert(back==before && panel==screen);
	}
	puts("PASS deferred overlapping scroll, fresh repaint, no stale output");
	puts("PASS exact deferred receipt, same file, new pixels, 3 ambiguous echoes stopped");
	// The driver echoed success without touching output. A fixed poison
	// byte of 0xa5 would incorrectly accept this legitimate fill colour.
	FrameClient frame;
	fault=Fault::Missing;
	n150_frame_rect fill{0,0,W,H,0,0,0xa5a5a5a5,N150_FRAME_FILL};
	assert(!frame.submit(queue,logical,front,90,5,&fill,1,1));
	assert(frame.traffic().issued==1 && frame.traffic().failed==1 && !frame.traffic().verified);
	assert(back==before && panel==screen);
	fault=Fault::None;
	puts("PASS padded horizontal/vertical scroll and reverse, padding and panel intact, "
		"5 bad bindings or sources rejected, missing uniform readback rejected");
}

int main()
{
	using namespace n150_render;
	puts("TL18 MODEL transports, synthetic ioctl and pixels. Physical device NOT_RUN.");
	tl18DesktopScene();
	assert(!live && opens==2 && closes==opens);
	tl18LayerScene();
	assert(!live && opens==4 && closes==opens);
	tl18FragmentScene(false);
	fault=Fault::Missing;
	tl18FragmentScene(true);
	fault=Fault::None;
	assert(!live && opens==8 && closes==opens);
	testTransfers();

	DesktopQueue queue;
	std::vector<uint8_t> in(N150_FRAME_BYTES,0x68),out(N150_FRAME_BYTES,0x7a);
	const auto original=in;
	const Surface logical{in.data(),in.size(),W,H,W*4},front{out.data(),out.size(),H,W,H*4};
	const n150_frame_rect ops[]={
		{W-1,H-1,1,1,0,0,0x12536729,N150_FRAME_FILL},
		{1,1,1918,1198,0,0,0,N150_FRAME_COPY},
		{0,1199,19,1,0,0,7,N150_FRAME_FILL}};
	for (auto bad:{Fault::Alias,Fault::OldPair,Fault::OldClient,Fault::OldGeneration,
			Fault::Lost,Fault::Late,Fault::Future,Fault::NoVerify,Fault::OtherOp,
			Fault::OtherInput,Fault::Missing,Fault::OtherPixel,Fault::Gap,Fault::BadLast}) {
		fault=bad;
		FrameClient frame;
		assert(!frame.submit(queue,logical,front,90,1,ops,3,1));
		const auto& t=frame.traffic();
		assert(!live && t.failed==1 && t.rejected==1 && !t.verified && !t.committed
			&& !t.completed && !t.pixels && !t.batches && in==original);
		const auto before=opens;
		fault=Fault::None;
		assert(!frame.submit(queue,logical,front,90,1,ops,3,10000000));
		assert(opens==before && in==original);
	}
	{
		FrameClient frame;
		const auto before=opens;
		auto reject=[&](n150_frame_rect a) {
			assert(!frame.submit(queue,logical,front,90,9,&a,1,1));
		};
		reject({0,0,0,1,0,0,0,N150_FRAME_FILL});
		reject({0,0,1,1,UINT32_MAX,0,0,N150_FRAME_COPY});
		reject({UINT32_MAX,0,1,1,0,0,0,N150_FRAME_COPY});
		reject({0,0,1,1,0,0,7,N150_FRAME_COPY});
		reject({0,0,1,1,0,1,7,N150_FRAME_FILL});
		reject({0,0,1,1,0,0,0,3});
		const n150_frame_rect overlap[]={ops[1],ops[1]};
		assert(!frame.submit(queue,logical,front,90,9,overlap,2,1));
		assert(!frame.submit(queue,logical,front,90,9,ops,17,1));
		assert(!frame.submit(queue,logical,front,90,9,nullptr,1,1));
		assert(!frame.submit(queue,logical,front,0,9,ops,3,1));
		assert(!frame.submit(queue,logical,logical,90,9,ops,3,1));
		assert(frame.traffic().invalid==11 && opens==before && in==original);
		fault=Fault::Absent;
		assert(!frame.submit(queue,logical,front,90,9,ops,3,1));
		fault=Fault::Offline;
		assert(!frame.submit(queue,logical,front,90,9,ops,3,1000001));
		fault=Fault::None;
		assert(!frame.submit(queue,logical,front,90,9,ops,3,2000000));
		assert(frame.traffic().unavailable==3 && in==original);
		assert(frame.submit(queue,logical,front,90,9,ops,3,2000001));
		const auto last=in;
		assert(!frame.submit(queue,logical,front,270,9,ops,3,2000002));
		assert(!frame.submit(queue,logical,front,90,8,ops,3,2000002));
		fault=Fault::Late;
		assert(!frame.submit(queue,logical,front,270,10,ops,3,2000003));
		assert(frame.traffic().verified==1 && frame.traffic().completed==1
			&& frame.traffic().submitted==2 && frame.traffic().failed==1 && in==last);
	}
	for (Fault mode:{Fault::NoPeer,Fault::StaleNoPeer,Fault::FalseNoPeer}) {
		FrameClient frame;
		fault=Fault::None;
		assert(frame.submit(queue,logical,front,90,9,ops,3,2000001));
		fault=mode;
		assert(!frame.qualify(N150_FRAME_RCS_DRAW));
		fault=Fault::None;
		const bool clean=mode==Fault::NoPeer;
		assert(live==clean && frame.traffic().verified==1);
		assert(frame.submit(queue,logical,front,90,9,ops,3,2000002)==clean);
		assert(frame.qualify(N150_FRAME_VCS_IP)==clean);
		assert(frame.traffic().completed==(clean ? 2u:1u));
	}
	for (Fault mode:{Fault::NoPeer,Fault::Lost,Fault::NoVerify,Fault::OldClient,Fault::Late,Fault::Gap}) {
		FrameClient frame;
		fault=Fault::None;
		assert(frame.submit(queue,logical,front,90,9,ops,3,2000001));
		fault=mode;
		assert(!frame.qualify(N150_FRAME_FINISH) && !live);
		assert(frame.traffic().failed==1 && !frame.qualify(N150_FRAME_FINISH));
	}
	for (auto video:{N150_FRAME_VCS_IDR,N150_FRAME_VCS_IP})
	for (Fault mode:{Fault::None,Fault::Lost,Fault::NoVerify,Fault::OldClient,Fault::Late,Fault::Gap}) {
		FrameClient frame;
		fault=Fault::None;
		const auto opened=opens;
		assert(!frame.qualify(N150_FRAME_VCS_IDR) && opens==opened);
		assert(frame.submit(queue,logical,front,90,9,ops,3,2000001));
		const auto before=in;
		fault=mode;
		assert(!frame.qualify(N150_FRAME_EXEC));
		assert(frame.qualify(video)==(mode==Fault::None));
		assert(!frame.qualify(N150_FRAME_VCS_IP));
		assert(!frame.qualify(N150_FRAME_VCS_IDR));
		assert(!frame.qualify(N150_FRAME_RCS_DRAW));
		const auto& t=frame.traffic();
		assert(t.completed==1 && t.submitted==1 && t.verified==1 && in==before
			&& t.controls==3 && opens==opened+1);
		if (mode==Fault::None) {
			assert(frame.submit(queue,logical,front,90,9,ops,3,2000002));
			assert(t.completed==2 && t.controls==4);
			assert(frame.qualify(N150_FRAME_RCS_DRAW));
			assert(!frame.qualify(N150_FRAME_RCS_DRAW) && t.controls==5);
			assert(frame.submit(queue,logical,front,90,9,ops,3,2000003));
			assert(t.completed==3 && t.verified==3 && t.controls==6);
			assert(frame.qualify(N150_FRAME_HEVC_MAIN) && !frame.qualify(N150_FRAME_HEVC_MAIN10));
			assert(frame.submit(queue,logical,front,90,9,ops,3,2000004));
			assert(!frame.qualify(N150_FRAME_HEVC_MAIN) && frame.qualify(N150_FRAME_HEVC_MAIN10));
			assert(!frame.qualify(N150_FRAME_FINISH));
			assert(frame.submit(queue,logical,front,90,9,ops,3,2000005));
			assert(t.completed==5 && t.verified==5 && t.controls==10);
			assert(frame.qualify(N150_FRAME_FINISH) && !live);
			assert(!frame.qualify(N150_FRAME_FINISH));
			assert(!frame.submit(queue,logical,front,90,9,ops,3,2000006));
			assert(t.completed==5 && t.controls==11 && !t.failed && opens==opened+1);
		} else assert(!live && t.failed==1);
	}
	{
		// ACQUIRE alone is not a completion. Exact repeats may be kept
		// only outside the first frame after a manual engine turn.
		FrameClient frame;
		std::vector<uint8_t> window(128*64*4,0x52);
		const LayerSource source{window.data(),128*4};
		const n150_frame_rect box{0,0,128,64,0,0,0,N150_FRAME_COPY};
		const auto draw=[&]{ return frame.submit(queue,logical,front,90,9,&box,1,1,&source); };
		const auto& t=frame.traffic();
		fault=Fault::Deferred;
		assert(!draw() && live && !t.completed && !frame.qualify(N150_FRAME_RCS_DRAW));
		fault=Fault::None;
		assert(draw() && draw() && t.completed==1 && t.keptFrames==1);
		assert(frame.qualify(N150_FRAME_RCS_DRAW));
		assert(!frame.qualify(N150_FRAME_VCS_IP));
		assert(draw() && t.completed==2 && t.keptFrames==1);
		assert(draw() && t.completed==2 && t.keptFrames==2);
		assert(frame.qualify(N150_FRAME_VCS_IP));
		fault=Fault::Deferred;
		assert(!draw() && live && t.completed==2 && t.keptFrames==2 && !t.failed);
		fault=Fault::None;
		assert(draw() && t.completed==3 && t.layerFrames==3 && t.keptFrames==2);
		assert(draw() && t.completed==3 && t.keptFrames==3 && !t.failed);
	}
	puts("PASS qualified RCS and VCS require fresh BCS, unchanged layers and DEFERRED");
	puts("PASS qualification exact echo, one shot, five damaged or missing receipts");
	assert(!live && opens==closes);
	puts("TL18 MODEL invalid=11 service_retry=3 terminal=14 binding_change=2 stale_after_success=1 partial_commits=0 PASS");
}
#endif
