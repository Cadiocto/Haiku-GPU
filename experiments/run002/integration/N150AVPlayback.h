// SPDX-License-Identifier: MIT
#ifndef N150_AV_PLAYBACK_H
#define N150_AV_PLAYBACK_H
#include "Controller.h"
#include "EventQueue.h"
#include "FilePlaylistItem.h"
#include "N150AVStats.h"
#include "N150AVMinute.h"
#include "N150PlaybackTrace.h"
#include "VideoView.h"
#include <Application.h>
#include <Bitmap.h>
#include <MediaRoster.h>
#include <Screen.h>
#include <TimeSource.h>
#include <Window.h>
#include <new>
#include <unistd.h>

namespace n150_av {

// Leave mixer and output ownership with the media server. We only hold
// roster references and observe the server-established connection.
struct Route {
	BMediaRoster* roster=nullptr;
	media_node mixer=media_node::null, output=media_node::null;
	BTimeSource* clock=nullptr;
	bool acquire()
	{
		roster=BMediaRoster::Roster();
		media_node source;
		const uint64 kinds=B_PHYSICAL_OUTPUT|B_BUFFER_CONSUMER|B_TIME_SOURCE;
		if (!roster || roster->GetAudioOutput(&output)!=B_OK
			|| (output.kind&kinds)!=kinds || output.node<=0
			|| roster->GetAudioMixer(&mixer)!=B_OK || !(mixer.kind&B_SYSTEM_MIXER)
			|| mixer.node==output.node || roster->GetTimeSource(&source)!=B_OK
			|| source.node!=output.node)
			return false;
		clock=roster->MakeTimeSourceFor(output);
		return clock && clock->ID()==output.node;
	}
	bool connected(Controller* controller)
	{
		media_source stream;
		media_destination in;
		if (!controller->Lock()) return false;
		const bool valid=controller->SampleAudioPath(mixer.node,output.node,stream,in);
		controller->Unlock();
		if (!valid || stream==media_source::null || in==media_destination::null)
			return false;
		media_input inputs[16];
		media_output outputs[4];
		int32 n=0, m=0;
		if (roster->GetConnectedInputsFor(mixer,inputs,16,&n)!=B_OK || n<1 || n>16)
			return false;
		bool producer=false;
		for (int32 i=0;i<n;++i)
			if (inputs[i].source==stream && inputs[i].destination==in
				&& inputs[i].format.type==B_MEDIA_RAW_AUDIO)
				producer=true;
		if (!producer || roster->GetConnectedOutputsFor(mixer,outputs,4,&m)!=B_OK
			|| m<1 || m>4 || roster->GetConnectedInputsFor(output,inputs,16,&n)!=B_OK
			|| n<1 || n>16)
			return false;
		for (int32 i=0;i<n;++i) {
			if (inputs[i].format.type!=B_MEDIA_RAW_AUDIO
				|| inputs[i].source==media_source::null)
				continue;
			for (int32 j=0;j<m;++j) {
				if (outputs[j].format.type==B_MEDIA_RAW_AUDIO
					&& outputs[j].source==inputs[i].source
					&& outputs[j].destination==inputs[i].destination)
					return true;
			}
		}
		return false;
	}
	bool release()
	{
		if (clock) clock->Release();
		bool ok=true;
		if (mixer.node!=media_node::null.node)
			ok=roster->ReleaseNode(mixer)==B_OK;
		if (output.node!=media_node::null.node)
			ok=roster->ReleaseNode(output)==B_OK && ok;
		return ok;
	}
};

class Panel final : public BWindow {
public:
	Panel():BWindow(BRect(320,210,1599,929),"N150 A/V 1080p",
		B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_RESIZABLE|B_NOT_CLOSABLE|B_NOT_ZOOMABLE|B_AVOID_FOCUS) {}
	bool QuitRequested() override { return false; }
};

class View final : public VideoView {
public:
	View(BRect area,BTimeSource* clock,N150PlaybackTrace* trace)
		: VideoView(area,"N150 A/V",B_FOLLOW_NONE),fClock(clock),fTrace(trace) {}

	void SetBitmap(const BBitmap* bitmap) override
	{
		const auto at=N150PlaybackTrace::VideoPTS();
		if (!bitmap || at<0) {
			VideoView::SetBitmap(bitmap);
			return;
		}
		if (LockLooperWithTimeout(10000)!=B_OK) {
			// Never retain the previous lease after returning to the consumer.
			VideoTarget::SetBitmap(bitmap);
			fTrace->Record("VIEW_MISS");
			return;
		}
		const auto space=bitmap->ColorSpace();
		const int stride=space==B_YCbCr422 ? 2 : (space==B_RGB32 || space==B_RGBA32 ? 4 : 0);
		const int frame=bitmap->Bounds()==BRect(0,0,1919,1079)
			? label(static_cast<const uint8_t*>(bitmap->Bits()),bitmap->BitsLength(),
				bitmap->BytesPerRow(),stride,N150PlaybackTrace::Rate()) : -1;
		const auto begin=system_time();
		// The production view takes this recursive looper lock, draws with
		// DrawBitmapAsync, then releases it. Sync fences the app_server call.
		VideoView::SetBitmap(bitmap);
		Sync();
		fTrace->Record("VIEW_SYNC",fClock->ID(),at,system_time()-begin,fClock->Now(),frame);
		UnlockLooper();
	}

private:
	BTimeSource* fClock;
	N150PlaybackTrace* fTrace;
};

struct Session {
	Route route;
	Controller* controller=nullptr;
	Panel* panel=nullptr;
	BReference<N150PlaybackTrace> trace;
	bool running=false;
	bigtime_t deadline=0, lastPerformance=-1, lastReal=-1;
	const char* phase="output";
	int execute()
	{
		if (!route.acquire()) return 2;
		phase="clip";
		entry_ref ref;
		const auto fps=N150PlaybackTrace::Rate();
		const char* clip=fps==30 ? "/boot/system/data/n150-av-30.mkv"
			: fps==60 ? "/boot/system/data/n150-av-60.mkv"
			: "/boot/system/data/n150-av-reference.mkv";
		if (get_ref_for_path(clip,&ref)!=B_OK)
			return 1;
		PlaylistItemRef a(new(std::nothrow) FilePlaylistItem(ref),true);
		PlaylistItemRef b(new(std::nothrow) FilePlaylistItem(ref),true);
		if (!a.IsSet() || !b.IsSet()) return 1;
		phase="controller";
		controller=new(std::nothrow) Controller;
		if (!controller || !controller->PlaybackTrace()) return 1;
		trace.SetTo(controller->PlaybackTrace());
		controller->SetVolume(0.25f);
		phase="view";
		panel=new(std::nothrow) Panel;
		if (!panel) return 1;
		auto* view=new(std::nothrow) View(panel->Bounds(),route.clock,trace.Get());
		if (!view) return 1;
		panel->AddChild(view);
		if (view->Window()!=panel) { delete view; return 1; }
		if (panel->Run()<B_OK) return 1;
		running=true;
		if (!panel->Lock()) return 1;
		panel->Show();
		panel->Unlock();
		controller->SetVideoView(view);
		deadline=system_time()+(fps ? 90000000 : 50000000);
		if (fps) {
			trace->Record("RATE_OPEN",fps,route.clock->Now(),system_time());
			if (!open(a) || !observe(2500000,6) || !sampleCPU("RATE_START")
				|| !observe(60000000,7) || !sampleCPU("RATE_END")
				|| !observe(500000,8)) return 2;
			phase="complete";
			return 0;
		}
		if (!open(a) || !observe(14000000,1)) return 2;
		trace->Record("PAUSE_REQUEST");
		controller->Pause();
		if (!observe(800000,2)) return 2;
		phase="seek";
		if (controller->SetFramePosition(100)<0) return 1;
		controller->Play();
		if (!observe(3000000,3) || !open(b) || !observe(1500000,4)
			|| !open(a) || !observe(1500000,5)) return 2;
		phase="complete";
		return 0;
	}

	bool sampleCPU(const char* type)
	{
		phase="incomplete";
		system_info system;
		cpu_info cpu[64];
		team_usage_info team;
		if (get_system_info(&system)!=B_OK || !system.cpu_count || system.cpu_count>64
			|| get_cpu_info(0,system.cpu_count,cpu)!=B_OK
			|| get_team_usage_info(getpid(),B_TEAM_USAGE_SELF,&team)!=B_OK
			|| team.user_time<0 || team.kernel_time<0 || team.user_time>INT64_MAX-team.kernel_time)
			return false;
		int64_t active=0;
		for (unsigned j=0;j<system.cpu_count;++j) {
			if (cpu[j].active_time<0 || cpu[j].active_time>INT64_MAX-active) return false;
			active+=cpu[j].active_time;
		}
		trace->Record(type,system.cpu_count,route.clock->Now(),system_time(),
			team.user_time+team.kernel_time,active);
		return true;
	}

	bool open(const PlaylistItemRef& item)
	{
		phase="open";
		if (system_time()>=deadline || controller->SetTo(item)!=B_OK) return false;
		if (controller->AudioTrackCount()!=1 || controller->VideoTrackCount()!=1)
			return false;
		// Metadata in the file is insufficient. Verify the selected
		// frame geometry, Controller time base, and the active PCM track.
		const auto fps=N150PlaybackTrace::Rate();
		if (fps) {
			if (!controller->Lock()) return false;
			int width=0, height=0;
			controller->GetSize(&width,&height);
			const auto interval=controller->TimeForFrame(fps);
			media_format audio;
			const bool pcm=controller->GetEncodedAudioFormat(&audio)==B_OK
				&& audio.type==B_MEDIA_RAW_AUDIO && audio.u.raw_audio.frame_rate==48000
				&& audio.u.raw_audio.channel_count==2;
			controller->Unlock();
			if (!pcm || width!=1920 || height!=1080 || interval!=1000000) return false;
			trace->Record("RATE_FORMAT",width,height,interval,
				int64_t(audio.u.raw_audio.frame_rate),audio.u.raw_audio.channel_count);
		}
		controller->Play();
		phase="mixer";
		return route.connected(controller);
	}

	bool observe(bigtime_t duration,int phaseID)
	{
		phase="clock";
		auto* clock=route.clock;
		const auto start=system_time();
		const auto until=start+duration;
		unsigned count=0;
		while (system_time()<until) {
			bigtime_t performance=0,real=0;
			float drift=0;
			const auto status=clock->GetTime(&performance,&real,&drift);
			const auto now=system_time();
			if (now>=deadline || now<start || status!=B_OK || !(drift>0 && drift<2))
				return false;
			if (clock->IsRunning() && performance>=0 && real>0 && real<=now
				&& now-real<=250000 && (performance!=lastPerformance || real!=lastReal)) {
				if (performance<=lastPerformance || real<=lastReal) return false;
				trace->Record("OUTPUT_CLOCK",clock->ID(),performance,real,now,phaseID);
				lastPerformance=performance;
				lastReal=real;
				++count;
			}
			snooze(50000);
		}
		// System-time extrapolation or IsRunning alone is insufficient.
		if (!count) return false;
		phase="mixer";
		return route.connected(controller);
	}

	bool close()
	{
		if (controller) {
			if (!controller->Lock()) return false;
			const auto thread=controller->Thread();
			controller->SetVideoTarget(NULL);
			controller->SetVideoView(NULL);
			controller->Unlock();
			if (controller->PostMessage(B_QUIT_REQUESTED)!=B_OK) return false;
			status_t result;
			status_t err;
			do err=wait_for_thread(thread,&result); while (err==B_INTERRUPTED);
			if (err!=B_OK) return false;
			controller=nullptr;
		}
		if (panel) {
			if (running && !panel->Lock()) return false;
			panel->Quit();
			panel=nullptr;
		}
		return route.release();
	}
};

inline int result(int rc,const char* phase,bool closed)
{
	const char* state=rc==0 ? "RECORDED" : rc==2 ? "BLOCKED" : "ERROR";
	if (printf("N150_AV_RESULT state=%s phase=%s closed=%u decode=CPU "
		"speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE\n",
		state,phase,unsigned(closed))<0 || fflush(stdout)) return 1;
	return rc;
}

inline int run(unsigned fps=0)
{
	if (fps && fps!=30 && fps!=60) return result(1,"rate",true);
	N150PlaybackTrace::Rate()=fps;
	if (getuid()!=geteuid() || getgid()!=getegid() || unsetenv("RENKU_N150_VAAPI_DEVICE")
		|| unsetenv("RENKU_N150_PRIVATE_VA") || setenv("WAVE511_DISABLE","1",1)
		|| setenv("RENKU_N150_AV_TRACE","1",1)) return result(1,"environment",true);
	N150PlaybackTrace::Suite()=true;
	status_t status=B_ERROR;
	BApplication app("application/x-vnd.RenkuOS-N150Player",&status);
	if (status!=B_OK || app.InitCheck()!=B_OK) return result(1,"application",true);
	BScreen screen;
	if (!screen.IsValid() || screen.Frame()!=BRect(0,0,1919,1199) || !BMediaRoster::IsRunning())
		return result(2,"screen_or_roster",true);
	if (!EventQueue::CreateDefault()) return result(1,"events",true);
	Session session;
	int rc=session.execute();
	const int64_t source=session.route.output.node;
	printf("N150_AV_ROUTE mixer=%lld output=%lld clock=%lld\n",
		(long long)session.route.mixer.node,(long long)source,
		(long long)(session.route.clock ? session.route.clock->ID() : -1));
	if (!session.close()) {
		// Outstanding callbacks must never see freed view/clock/event objects.
		result(1,"close",false);
		_exit(1);
	}
	EventQueue::DeleteDefault();
	if (session.trace.IsSet()) {
		for (unsigned i=0;i<100 && session.trace->CountReferences()!=1;++i) snooze(10000);
		int status=1;
		if (fps) {
			Minute* minute=new(std::nothrow) Minute(source,fps);
			if (minute && session.trace->ReadFinal(minute->bounds)
				&& session.trace->ReadFinal(*minute))
				status=minute->report() ? 0 : 2;
			delete minute;
		} else {
			Stats* stats=new(std::nothrow) Stats(source);
			if (stats && session.trace->ReadFinal(*stats))
				status=stats->report() ? 0 : 2;
			delete stats;
		}
		if (status==1 || (!rc && status==2)) {
			session.phase=status==1 ? "trace" : "incomplete";
			rc=status;
		}
		session.trace.Unset();
	}
	return result(rc,session.phase,true);
}
}
#endif
