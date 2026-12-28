// SPDX-License-Identifier: MIT
// Ordinary Interface Kit client. No driver node, ioctl, role or mode switch.
#include <Application.h>
#include <Bitmap.h>
#include <OS.h>
#include <Region.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>
#include <stdlib.h>
#include <new>
#include <atomic>
#include <initializer_list>
#include "N150DesktopRun.h"
#include "N150FrameSampler.h"
#include "N150Qualification.h"

namespace {
using namespace n150_run;
using Mode=n150_render::FrameSampler::Mode;
constexpr unsigned limit=4096;
std::atomic<int> exitCode{1};

BRect rect(Area r)
{
	return BRect(r.x,r.y,r.x+r.w-1,r.y+r.h-1);
}

int64_t cpuTime(team_id team)
{
	team_usage_info t{};
	return team>=0 && get_team_usage_info(team,B_TEAM_USAGE_SELF,&t)==B_OK
		&& t.user_time>=0 && t.kernel_time>=0 ? t.user_time+t.kernel_time:-1;
}

team_id findServer()
{
	int32 index=0;
	team_info team{};
	team_id result=-1;
	while (get_next_team_info(&index,&team)==B_OK) {
		if (strcmp(team.name,"app_server")) continue;
		if (result!=-1) return -1;
		result=team.team;
	}
	return result;
}

Mode timing(BScreen& screen)
{
	display_mode mode{};
	if (!screen.IsValid() || screen.GetMode(&mode)!=B_OK
		|| screen.Frame()!=BRect(0,0,1919,1199)) return {};
	const auto& t=mode.timing;
	return {t.pixel_clock,t.h_total,t.v_total,t.h_display,t.v_display,
		(t.flags&B_TIMING_INTERLACED)!=0};
}

class RunView final : public BView {
public:
	RunView(BRect bounds,Scene dimensions,Mode mode,bool software,unsigned frames):
		BView(bounds,"N150 desktop",B_FOLLOW_NONE,B_WILL_DRAW|B_PULSE_NEEDED),
		scene(dimensions),original(mode),cpu(software),count(frames),
		reference(bounds,B_RGB32),capture(bounds,B_RGB32),server(findServer())
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}
	bool init() {
		for (const auto* image:{&reference,&capture}) {
			if (image->InitCheck()!=B_OK || !image->Bits()
				|| image->BytesPerRow()!=int(scene.w*4)
				|| image->BitsLength()<scene.w*scene.h*4) return false;
		}
		scene.seed(words());
		return true;
	}
	void Draw(BRect) override {
		if (next) { interrupted=true; return; }
		SetDrawingMode(B_OP_COPY);
		DrawBitmap(&reference);
		drawn=true;
	}
	void Pulse() override {
		if (done) return;
		if (interrupted) return stop("exposure");
		if (++pulses<=12) return;
		if (!drawn) return stop("no initial draw");
		if (next==count) {
			if (++settle<5) return;
			return audit();
		}
		const auto op=scene.step(next);
		if (!next) before={cpuTime(B_CURRENT_TEAM),cpuTime(server)};
		auto& stamp=stamps[next];
		stamp.start=system_time();
		if (scene.w!=1920) {
			// Stay on the left half, leaving room for video and 3D windows.
			const int pos=next%320;
			Window()->MoveTo(0,50+3*(pos<=160 ? pos:320-pos));
			++moves;
		}
		if (cpu) {
			scene.cpu(words(),op);
			for (unsigned i=0;i<op.count;++i) {
				const BRect dst=rect(op.dst[i]);
				DrawBitmapAsync(&reference,dst,dst);
			}
		} else if (op.kind==Step::Copy) {
			const auto& d=op.dst[0];
			CopyBits(rect({op.x,op.y,d.w,d.h}),rect(d));
		} else {
			SetHighColor((op.color>>16)&255,(op.color>>8)&255,op.color&255,255);
			if (op.kind==Step::Fill) FillRect(rect(op.dst[0]));
			else {
				BRegion region;
				for (unsigned i=0;i<op.count;++i) region.Include(rect(op.dst[i]));
				if (region.CountRects()!=int(op.count)) return stop("bad batch");
				FillRegion(&region);
			}
		}
		Sync();
		stamp.end=system_time();
		if (++next==count) after={cpuTime(B_CURRENT_TEAM),cpuTime(server)};
	}
private:
	uint32_t* words() { return static_cast<uint32_t*>(reference.Bits()); }
	void stop(const char* reason) {
		if (reason) fprintf(stderr,"TL18_ABORT %s frame=%u\n",reason,next);
		done=true;
		Window()->PostMessage(B_QUIT_REQUESTED);
	}
	void audit() {
		BScreen screen(Window());
		auto area=Window()->Frame();
		if (!original.same(timing(screen)) || area.IntegerWidth()+1!=int(scene.w)
			|| area.IntegerHeight()+1!=int(scene.h) || !screen.Frame().Contains(area))
			return stop("output changed");
		// App_server logical RGB readback only. No captured pixels are saved.
		if (screen.ReadBitmap(&capture,false,&area)!=B_OK) return stop("readback");
		if (!cpu) for (unsigned i=0;i<count;++i) scene.cpu(words(),scene.step(i));
		const auto bad=scene.mismatches(words(),static_cast<uint32_t*>(capture.Bits()));
		report(scene,cpu,count,original.interval(),stamps,before,after,bad,moves);
		exitCode=bad ? 1:0;
		stop(bad ? "pixel mismatch":nullptr);
	}
	Scene scene;
	Mode original;
	bool cpu;
	unsigned count;
	BBitmap reference,capture;
	team_id server;
	Sample stamps[limit]{};
	Usage before{},after{};
	unsigned pulses=0,next=0,moves=0,settle=0;
	bool done=false,drawn=false,interrupted=false;
};

class Trigger final : public BView {
public:
	Trigger(BRect bounds,n150_qualification::Command& pending):
		BView(bounds,"N150 qualification",B_FOLLOW_NONE,B_WILL_DRAW|B_PULSE_NEEDED),
		command(pending) {}
	void Pulse() override {
		if (done) return;
		n150_qualification::Response answer{};
		const int status=command.poll(answer);
		if (!status) {
			// A normal opaque draw asks app_server to use its existing route.
			// The tool itself cannot request a role or open the render device.
			SetDrawingMode(B_OP_COPY);
			SetHighColor(30,80,100+(draws++%100),255);
			FillRect(BRect(0,0,191,95));
			Sync();
			return;
		}
		done=true;
		if (status>0) {
			printf("TL18_QUAL op=%u ok=%u completed=%llu elapsed_us=%lld gen=%llu client=%llu completed_before=%llu\n",
				answer.request.op,answer.ok,(unsigned long long)answer.completed,
				(long long)answer.elapsed,(unsigned long long)answer.generation,
				(unsigned long long)answer.client,(unsigned long long)answer.completed);
			if (answer.ok) exitCode=0;
		} else fprintf(stderr,"TL18_QUAL reply missing or invalid\n");
		Window()->PostMessage(B_QUIT_REQUESTED);
	}
private:
	n150_qualification::Command& command;
	bool done=false;
	unsigned draws=0;
};

int manual(uint32_t op)
{
	BApplication app("application/x-vnd.RenkuOS-N150DesktopRun");
	if (app.InitCheck()!=B_OK) return 1;
	n150_qualification::Command command;
	const BRect bounds(0,0,191,95);
	auto* window=new(std::nothrow) BWindow(bounds,"N150 Qualification",B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL,B_NOT_RESIZABLE|B_NOT_ZOOMABLE|B_CLOSE_ON_ESCAPE|B_QUIT_ON_WINDOW_CLOSE);
	if (!window) return 1;
	auto* view=new(std::nothrow) Trigger(bounds,command);
	if (!view || !command.start(op)) {
		fprintf(stderr,"TL18_QUAL packaged client or mailbox unavailable\n");
		delete view;
		window->Quit();
		return 1;
	}
	window->AddChild(view);
	window->SetPulseRate(150000);
	window->Show();
	app.Run();
	return exitCode.load();
}
}

int main(int argc,char** argv)
{
	if (argc==2 && !strcmp(argv[1],"--qualify-vcs")) return manual(N150_FRAME_VCS_IDR);
	if (argc==2 && !strcmp(argv[1],"--qualify-rcs")) return manual(N150_FRAME_RCS_DRAW);
	if (argc!=4 || (strcmp(argv[1],"--cpu") && strcmp(argv[1],"--server"))
		|| (strcmp(argv[2],"full") && strcmp(argv[2],"window"))) {
		fprintf(stderr,"usage: n150_desktop_run --cpu|--server full|window 480..4096 (multiple of 8)\n       n150_desktop_run --qualify-vcs|--qualify-rcs\n");
		return 2;
	}
	char* end=nullptr;
	const unsigned long count=strtoul(argv[3],&end,10);
	if (*end || count<480 || count>limit || count%8) return 2;
	BApplication app("application/x-vnd.RenkuOS-N150DesktopRun");
	if (app.InitCheck()!=B_OK) return 1;
	BScreen screen;
	const auto mode=timing(screen);
	if (mode.interval()<1000 || mode.interval()>100000) return 1;
	const Scene scene(!strcmp(argv[2],"window"));
	const BRect bounds=rect({0,0,scene.w,scene.h});
	auto* window=new(std::nothrow) BWindow(bounds,"N150 Desktop Run",B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL,B_NOT_RESIZABLE|B_NOT_ZOOMABLE|B_CLOSE_ON_ESCAPE|B_QUIT_ON_WINDOW_CLOSE);
	if (!window) return 1;
	auto* view=new(std::nothrow) RunView(bounds,scene,mode,!strcmp(argv[1],"--cpu"),count);
	if (!view || !view->init()) { delete view; window->Quit(); return 1; }
	window->AddChild(view);
	window->SetPulseRate(mode.interval());
	window->Show();
	app.Run();
	return exitCode.load();
}
