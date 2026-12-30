// SPDX-License-Identifier: MIT
// Use the checked packet builder and production sparse copy loops. The
// transfer target and synchronous BLT engine are isolated Linux RAM.
#include "model.h"
#include "RenderAbi.h"
#include "RenderFrameAbi.h"
#include "LargeBlt.h"
#ifdef MOVE_TEST
#include "DesktopFrames.h"
#endif
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstring>
#include <fcntl.h>
#include <vector>
#ifdef PAIR_CLOCK
#include <time.h>
static int64_t threadCpu()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
#endif

Model model;
namespace {
constexpr int handle=97;
using namespace n150_copy;
using status_t=int;
constexpr status_t B_OK=0;
constexpr size_t W=N150_FRAME_WIDTH;
static uint32_t src[kFrameBytes/4],dst[kFrameBytes/4];
bool uploading;

status_t user_memcpy(void* to,const void* from,size_t length)
{
	++model.transfers;
	(uploading ? model.upload:model.download)+=length;
	memcpy(to,from,length);
	return B_OK;
}
#include "transfer.inc"

#ifdef MOVE_TEST
// Replay the packed move on the real RAM staging code as well. A previous
// batch can come from an unrelated scene. Its old spans must disappear
// without touching gaps in either the source or the destination.
void auditMove(const n150_frame_command& c,FrameList batch)
{
	static std::vector<uint64_t> input(kFrameBytes/8),output(kFrameBytes/8),tables(kFrameTables*512);
	static std::vector<uint8_t> shadow(DesktopFrames::storage);
	static DesktopFrames images{{{tables.data(),{}},{input.data(),{}},{output.data(),{}}},shadow.data()};
	const bool previous=images.readback.projected;
	if (previous) assert(images.match(false));
	batch.regionOutput=true;
	memcpy(images.spare(),src,kFrameBytes);
	assert(images.stage(batch,images.spare(),previous) && images.readback.projected);
	assert(images.match(true));
	assert(!memcmp(input.data(),reinterpret_cast<const void*>(c.input),kFrameBytes));
	assert(!memcmp(output.data(),reinterpret_cast<const void*>(c.output),kFrameBytes));
	size_t bytes=0;
	for (unsigned i=0;i<c.count;++i) {
		const auto& r=c.rect[i];
		assert(r.op==N150_FRAME_COPY && r.fromX==r.x && r.fromY==r.y);
		for (unsigned y=r.y;y<r.y+r.h;++y) {
			const auto at=y*W+r.x;
			memcpy(reinterpret_cast<uint8_t*>(output.data())+4*at,dst+at,4*r.w);
			bytes+=4*r.w;
		}
	}
	assert(images.match(false) && images.capture(images.spare())==bytes && images.match(false));
	assert(!memcmp(images.spare(),src,kFrameBytes));
}
#endif

// Deliberately separate from the timed workload. Reconstruct the expected
// masks without using the client's sort or gap loops. Check every byte.
void audit(const n150_frame_command& c)
{
	const auto* input=reinterpret_cast<const uint8_t*>(c.input);
	const auto* output=reinterpret_cast<const uint8_t*>(c.output);
	std::vector<uint8_t> in(kFrameBytes,0);
	for (unsigned i=0;i<c.count;++i) {
		const auto& r=c.rect[i];
		if (r.op==N150_FRAME_COPY) for (unsigned y=0;y<r.h;++y) {
			const auto at=4*((r.fromY+y)*W+r.fromX);
			memcpy(in.data()+at,input+at,4*r.w);
		}
	}
	assert(!memcmp(in.data(),input,kFrameBytes));
	auto out=in;
	for (unsigned i=0;i<c.count;++i) {
		const auto& r=c.rect[i];
		for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
			uint32_t pixel=r.color;
			if (r.op==N150_FRAME_COPY)
				memcpy(&pixel,input+4*((r.fromY+y)*W+r.fromX+x),4);
			pixel=~pixel;
			memcpy(out.data()+4*((r.y+y)*W+r.x+x),&pixel,4);
		}
	}
	assert(!memcmp(out.data(),output,kFrameBytes));
}
}

extern "C" int __wrap_open(const char* name,int mode,...)
{
	assert(!model.open && mode==O_RDWR && !strcmp(name,RENKU_N150_RENDER_DEVICE));
	++model.opens;
	model.open=true;
	return handle;
}

extern "C" int __wrap_close(int file)
{
	assert(model.open && file==handle);
	++model.closes;
	model.open=false;
	return 0;
}

#ifdef N150_SCROLL_CLOCK
void measurePreparation(Timer::time_point,int64_t);
#endif

extern "C" int __wrap_ioctl(int file,unsigned long code,...)
{
	const auto started=Timer::now();
#ifdef PAIR_CLOCK
	const auto cpuStart=threadCpu();
#ifdef N150_SCROLL_CLOCK
	measurePreparation(started,cpuStart);
#endif
#endif
	assert(model.open && file==handle && code==N150_FRAME_CONTROL);
	va_list args;
	va_start(args,code);
	auto& cmd=*va_arg(args,n150_frame_command*);
	assert(va_arg(args,size_t)==sizeof(cmd));
	va_end(args);
	assert(cmd.version==N150_FRAME_VERSION);
	if (cmd.operation==N150_FRAME_ACQUIRE) {
		assert(!model.sequence && model.opens==1);
		cmd.client=3;
		cmd.generation=7;
		cmd.source=17;
		cmd.destination=18;
	} else {
		assert(cmd.operation==N150_FRAME_REGIONS && cmd.count && cmd.count<=16);
#ifdef WINDOW_TEST
		extern uintptr_t windowScratch;
		windowScratch=cmd.input;
#endif
		assert(cmd.completed==model.sequence && cmd.submitted==model.sequence+1);
		assert(cmd.generation==7 && cmd.client==3 && cmd.source==17 && cmd.destination==18);
#ifdef MOVE_TEST
		extern bool moveDeferred;
		if (moveDeferred) {
			cmd.operation=N150_FRAME_DEFERRED;
			cmd.submitted=0;
			return 0;
		}
#endif
		FrameList list{1,N150_FRAME_WIDTH,N150_FRAME_HEIGHT,cmd.count,{}};
		for (unsigned i=0;i<cmd.count;++i) {
			const auto& r=cmd.rect[i];
			list.rect[i]={r.x,r.y,r.w,r.h,r.fromX,r.fromY,r.color,BltOperation(r.op)};
		}
		FramePackets packets{};
		assert(packFrame(list,packets) && packets.count==cmd.count);
		if (model.audit) audit(cmd);
#ifdef WINDOW_TEST
		extern bool windowDeferred;
		if (windowDeferred) {
			cmd.operation=N150_FRAME_DEFERRED;
			cmd.submitted=0;
			return 0;
		}
#endif
		uploading=true;
		assert(transferRegions(cmd,src,true)==B_OK);
		for (unsigned i=0;i<cmd.count;++i) {
			const auto& r=cmd.rect[i];
			for (unsigned y=0;y<r.h;++y) {
				auto* target=dst+(r.y+y)*W+r.x;
				if (r.op==N150_FRAME_FILL) std::fill_n(target,r.w,r.color);
				else memcpy(target,src+(r.fromY+y)*W+r.fromX,r.w*4);
			}
		}
#ifdef MOVE_TEST
		if (cmd.count>1 && model.audit) auditMove(cmd,list);
#endif
		model.blits+=cmd.count;
		cmd.completed=++model.sequence;
		cmd.verified=1;
		uploading=false;
		if (!model.drop) assert(transferRegions(cmd,dst,false)==B_OK);
		if (model.gap) {
			assert(model.gapFromEnd<kFrameBytes);
			reinterpret_cast<uint8_t*>(cmd.output)[kFrameBytes-1-model.gapFromEnd]^=1;
		}
	}
#ifdef PAIR_CLOCK
	model.ioctlCpuNs+=threadCpu()-cpuStart;
#endif
	model.ioctlNs+=elapsed(started);
#ifdef ADMISSION_PROBE
	extern bool lostCompletion;
	if (lostCompletion && cmd.operation==N150_FRAME_REGIONS) return -1;
#endif
	return 0;
}
