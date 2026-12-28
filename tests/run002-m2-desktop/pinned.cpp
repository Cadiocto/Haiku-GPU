// SPDX-License-Identifier: MIT
// The three instrumented methods come directly from the staged OS sources.
// Clock, windowing, scheduling, monitor, display and debug output are fixtures.
#include "N150TiledRenderer.h"
#include "N150FrameSampler.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using bigtime_t=int64_t;
using status_t=int;
enum { B_OK=0, B_INTERRUPTED=-1, B_TIMED_OUT=-2, B_UNSUPPORTED=-3,
	B_SYSTEM_TIMEBASE=1, B_TIMING_INTERLACED=1<<28 };
constexpr bigtime_t kFrameInterval=16667;
static bigtime_t tick=0;
static unsigned signals=0,waits=0,frames=0,posted=0;
static std::vector<std::string> lines;
bigtime_t system_time() { return ++tick; }
void snooze_until(bigtime_t due,int) { assert(due>tick); tick=due; }
status_t acquire_sem(int)
{
	if (!signals++) return B_INTERRUPTED;
	return signals>241 ? B_UNSUPPORTED:B_OK;
}
struct thread_info { bigtime_t user_time,kernel_time; };
int find_thread(const char*) { return 7; }
status_t get_thread_info(int id,thread_info* info)
{
	assert(id==7);
	*info={90,10};
	return B_OK;
}
__attribute__((format(printf,1,2))) void debug_printf(const char* fmt,...)
{
	char text[512];
	va_list args;
	va_start(args,fmt);
	const auto n=vsnprintf(text,sizeof(text),fmt,args);
	va_end(args);
	assert(n>0 && n<int(sizeof(text)));
	lines.emplace_back(text);
}
struct BRegion {};
struct display_mode {
	struct { uint32_t pixel_clock; uint16_t h_total,v_total,h_display,v_display; uint32_t flags; } timing;
};
struct HWInterface {
	void GetMode(display_mode* mode) {
		mode->timing={frames<=120 ? 123750u:148500u,2200,1125,1920,1080,0};
	}
	status_t WaitForRetrace(bigtime_t timeout) {
		assert(timeout==16667);
		const status_t values[]{B_OK,B_TIMED_OUT,B_UNSUPPORTED};
		return values[waits++%3];
	}
	virtual void ReportDesktopTraffic() {}
};
struct AccelerantHWInterface:HWInterface {
	bool held=false;
	bool LockFloatingOverlays() { assert(!held); return held=true; }
	void UnlockFloatingOverlays() { assert(held); held=false; }
	n150_render::DesktopQueue fDesktopQueue;
	void ReportDesktopTraffic() override;
};
struct Desktop {
	AccelerantHWInterface hw;
	::HWInterface* HWInterface() { return &hw; }
	bool LockSingleWindow() { return true; }
	void UnlockSingleWindow() {}
};
struct Compositor {
	Desktop* fDesktop;
	bool fQuit=false,fUsesRetrace=false,fReportedPacing=false;
	bigtime_t fNextFrame=0;
	int fWakeSem=0;
	bool _StepWobbles() { return false; }
	void _CompositeDamage(BRegion*,bigtime_t* submitted) {
		++frames;
		*submitted=tick-1;
		tick+=40;
	}
	void _ScheduleFrame() { assert(false); }
	void _Present(BRegion&) { ++posted; tick+=17; }
	void _Run();
	status_t _WaitForFrame();
};
#include "methods.inc"
int main()
{
	Desktop d;
	Compositor c{&d};
	c._Run();
	assert(frames==240 && waits==240 && posted==160 && !d.hw.held);
	assert(lines.size()==5 && lines[1].find("mode_us=20000")!=std::string::npos
		&& lines[3].find("mode_us=16667")!=std::string::npos);
	for (int k:{1,3}) {
		assert(lines[k].find("retrace=40 timeout=40 other=40")!=std::string::npos);
		assert(lines[k].find("damage_n=120")!=std::string::npos);
		assert(lines[k+1].find("TL16 queue_total ioctl=0 blt=0")!=std::string::npos);
	}
	if (std::getenv("TL17_DUMP_BATCHES"))
		for (const auto& line : lines) std::fputs(line.c_str(), stdout);
	puts("PASS pinned Compositor::_Run, _WaitForFrame, ReportDesktopTraffic, "
		"240 fixture frames, two mode samples, 160 deferred presents, 80 direct updates");
}
