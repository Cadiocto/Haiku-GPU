// SPDX-License-Identifier: MIT
// Drive the staged app_server reporter with deterministic pixel clocks
// and actual FrontSampler windows. Only the snapshots are production code.
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "N150FrameSampler.h"
#include "N150FrameClient.h"
using namespace n150_render;
enum { B_RGB32=8, B_TIMING_INTERLACED=16 };
static int64_t tick=0;
static unsigned depth=0,lines=0;
static int64_t system_time() { assert(depth==2); return tick; }

static void debug_printf(const char* fmt,...) __attribute__((format(printf,1,2)));
static void debug_printf(const char* fmt,...)
{
	assert(!depth);
	char bytes[512];
	va_list ap;
	va_start(ap,fmt);
	const auto n=vsnprintf(bytes,sizeof(bytes),fmt,ap);
	va_end(ap);
	assert(n>0 && unsigned(n)<sizeof(bytes) && bytes[n-1]=='\n');
	++lines;
	if (depth==0 && (!strncmp(bytes,"app_server TL18 ",16)
		|| !strncmp(bytes,"app_server N150_WINDOW_BLT ",27)))
		fputs(bytes,stdout);
}
struct Buffer {
	unsigned width,height;
	unsigned Width() const { assert(depth==2); return width; }
	unsigned Height() const { assert(depth==2); return height; }
	unsigned BytesPerRow() const { assert(depth==2); return width*4; }
	unsigned ColorSpace() const { assert(depth==2); return B_RGB32; }
};
struct AccelerantHWInterface {
	struct {
		struct {
			unsigned h_display=1200,v_display=1920,h_total=1648,v_total=1987;
			unsigned pixel_clock=196474,flags=0;
		} timing;
	} fDisplayMode;
	Buffer panelBuffer{1200,1920},viewBuffer{1920,1200};
	bool fFlipping=false,busy=false,overlayBusy=false;
	int fRotation=270;
	uint64_t fDesktopGeneration=22;
	bool LockParallelAccess() { assert(!depth); if (busy) return false; depth=1; return true; }
	void UnlockParallelAccess() { assert(depth==1); depth=0; }
	bool LockFloatingOverlays() { assert(depth==1); if (overlayBusy) return false; depth=2; return true; }
	void UnlockFloatingOverlays() { assert(depth==2); depth=1; }
	Buffer* FrontBuffer() { assert(depth==2); return &panelBuffer; }
	Buffer* DrawingBuffer() { assert(depth==2); return &viewBuffer; }
	struct {
		Counts counts() const { return {}; }
		Traffic traffic() const { return {}; }
	} fDesktopQueue;
	struct {
		FrameTraffic data;
		FrameLatency history;
		FrameTraffic traffic() const { assert(depth==2); return data; }
		FrameLatency latency() const { assert(depth==2); return history; }
	} fFrameClient;
	FrontSampler fFrontSampler;
	void ReportDesktopTraffic();
};
#include "cadence.inc"

int main()
{
	AccelerantHWInterface app{};
	app.busy=true;
	app.ReportDesktopTraffic();
	app.busy=false;
	app.overlayBusy=true;
	app.ReportDesktopTraffic();
	app.overlayBusy=false;
	assert(depth==0 && lines==0);
	auto& frame=app.fFrameClient.data;
	frame.generation=73;
	frame.client=4;
	frame.source=21474836478;
	frame.destination=21474836479;
	tick=9900000;
	for (unsigned i=1;i<=420;++i) {
		tick+=i>=375 && i<=378 ? 33334:16667;
		frame.attempted=frame.submitted=frame.issued=frame.verified=frame.completed=frame.controls=i;
		frame.copies=i;
		frame.pixels=i*4096;
		frame.committed=frame.uploaded=frame.downloaded=frame.pixels*4;
		app.fFrameClient.history.add(300+i%31);
		app.fFrontSampler.record(22,270,tick-20,tick,4096,true,false);
		if (i==120 || i==180 || i==300 || i==420) {
			tick+=5;
			app.ReportDesktopTraffic();
			tick-=5;
			assert(!depth);
		}
	}
	return ferror(stdout)?1:0;
}
