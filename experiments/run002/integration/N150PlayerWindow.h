// SPDX-License-Identifier: MIT
// Explicit private N150Player command only. One fixed file, two visible
// windows, one coordinator. Never open a render node or launch a retry.
#pragma once

#include <Application.h>
#include <Bitmap.h>
#include <Entry.h>
#include <MediaFile.h>
#include <MediaRoster.h>
#include <MediaTrack.h>
#include <OS.h>
#include <Region.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "N150DesktopRun.h"
#include "MediaTrackVideoSupplier.h"
#include "ProxyVideoSupplier.h"
#include "VideoView.h"

// Preserve ReadFrames count and all original header fields, including
// EOS. The GUI supplier normally exports only the timestamp and status.
// Scope the observation to one FillBuffer call on this thread. Never
// retain a pointer into the supplier or the Media Kit after it returns.
namespace n150_player {
struct Observation {
	void* target;
	media_header header{};
	int64 count=-1;
	unsigned calls=0;
};
static thread_local Observation* reading=nullptr;
}
void n150ObserveRead(void* target,int64 count,const media_header& header)
{
	auto* r=n150_player::reading;
	if (!r) return;
	if (++r->calls==1 && target==r->target) {
		r->count=count;
		if (count==1) r->header=header;
	}
}

namespace n150_player {
using Clock = bigtime_t;
constexpr unsigned width=256,height=144,pixels=width*height,bytes=pixels*4;
constexpr Clock pts[]={0,33000,67000,100000,133000,167000,200000,233000};
constexpr unsigned frames=sizeof(pts)/sizeof(pts[0]);
constexpr Clock timeout=10000000;

// BMediaFile::ReleaseTrack returns B_OK after deleting a track even if
// its decoder destructor failed to close the child. Track the one copy
// session through that destructor, on this synchronous ReadFrames path.
// Ordinary playback remains free to seek or fall back before the first
// packet. This guard records no GPU verdict and gives no device access.
enum class CopyPhase { Idle, Ready, Reserved, Open, Closed, Failed };
static CopyPhase copyPhase=CopyPhase::Idle;
static int64_t worker=-1;
extern "C" __attribute__((visibility("default")))
int n150_player_copy_v1(unsigned event,int64_t pid,uint64_t count,uint64_t downloaded)
{
	if (copyPhase==CopyPhase::Idle) return 1;
	if (event==0 && copyPhase==CopyPhase::Ready && !pid && !count && !downloaded)
		copyPhase=CopyPhase::Reserved;
	else if (event==1 && copyPhase==CopyPhase::Reserved && pid>0 && pid!=getpid()
		&& !count && !downloaded) {
		worker=pid;
		copyPhase=CopyPhase::Open;
	} else if (event==2 && copyPhase==CopyPhase::Open && pid==worker && count==frames
		&& downloaded==frames*pixels*3/2)
		copyPhase=CopyPhase::Closed;
	else {
		copyPhase=CopyPhase::Failed;
		return 0;
	}
	return 1;
}

inline BRect rect(n150_run::Area r)
{
	return BRect(r.x,r.y,r.x+r.w-1,r.y+r.h-1);
}

inline bool valid(BBitmap& b,unsigned w,unsigned h)
{
	return b.InitCheck()==B_OK && b.Bits() && b.BytesPerRow()==int(4*w)
		&& b.BitsLength()==4*w*h;
}

inline bool waitUntil(Clock when,Clock deadline)
{
	if (when>deadline) return false;
	for (;;) {
		const Clock now=system_time();
		if (now<0 || now>=deadline) return false;
		if (now>=when) return true;
		const auto rc=snooze(when-now);
		if (rc!=B_OK && rc!=B_INTERRUPTED) return false;
	}
}

class DesktopView : public BView {
public:
	explicit DesktopView(BRect bounds):BView(bounds,"N150 mixed",B_FOLLOW_NONE,B_WILL_DRAW) {}
	void detach() {}
};

// Use the same GUI presentation target as MainWin. Only the coordinator
// and the fixed video rectangle are specific to the automated test.
class MovieView : public VideoView {
public:
	explicit MovieView(BRect bounds):VideoView(bounds,"N150 H.264",B_FOLLOW_NONE) {}
	void detach() { SetBitmap(nullptr); }
};
template<class View> class Canvas final : public View {
public:
	using View::Window;
	using View::Sync;
	Canvas(BRect bounds):View(bounds),image(bounds,B_RGB32),capture(bounds,B_RGB32)
	{
		this->SetViewColor(B_TRANSPARENT_COLOR);
	}
	~Canvas() override { this->detach(); }
	void Draw(BRect) override {
		// Once the first operation was issued, never conceal an exposure
		// by painting the CPU reference back over a failed desktop BLT.
		if (started) { exposed=true; return; }
		this->SetDrawingMode(B_OP_COPY);
		this->DrawBitmap(&image);
		Sync();
		drawn=true;
	}
	uint32_t* words() { return static_cast<uint32_t*>(image.Bits()); }
	bool check(BRect area) {
		BScreen screen(Window());
		if (exposed || Window()->IsHidden() || area!=Window()->Frame() || !screen.IsValid()
			|| screen.Frame()!=BRect(0,0,1919,1199) || !screen.Frame().Contains(area)) return false;
		auto* observed=static_cast<uint32_t*>(capture.Bits());
		const unsigned n=image.BitsLength()/4;
		for (unsigned i=0;i<n;++i) observed[i]=~words()[i];
		if (screen.ReadBitmap(&capture,false,&area)!=B_OK) return false;
		for (unsigned i=0;i<n;++i)
			if ((observed[i]^words()[i])&0xffffff) return false;
		return true;
	}
	BBitmap image,capture;
	bool drawn=false,started=false,exposed=false;
};

class Panel final : public BWindow {
public:
	Panel(BRect area,const char* title):BWindow(area,title,B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL,B_NOT_RESIZABLE|B_NOT_CLOSABLE|B_NOT_ZOOMABLE|B_AVOID_FOCUS) {}
	bool QuitRequested() override { return false; }
};

// Each operation holds just its own window lock. In particular no looper
// lock spans DecodedFormat, ReadFrames, EOS, ReleaseTrack or a PTS wait.
template<class View> struct Surface {
	Panel* panel=nullptr;
	Canvas<View>* view=nullptr;
	BRect area;
	bool running=false;

	bool open(BRect frame,const char* title,Clock deadline) {
		area=frame;
		panel=new(std::nothrow) Panel(frame,title);
		if (!panel) return false;
		view=new(std::nothrow) Canvas<View>(panel->Bounds());
		if (!view) return false;
		panel->AddChild(view);
		if (view->Window()!=panel) { delete view; view=nullptr; return false; }
		const unsigned w=area.IntegerWidth()+1,h=area.IntegerHeight()+1;
		if (!valid(view->image,w,h) || !valid(view->capture,w,h)
			|| view->image.Bits()==view->capture.Bits()) return false;
		for (unsigned i=0;i<w*h;++i) view->words()[i]=0xff000000u|i;
		if (panel->Run()<B_OK) return false;
		running=true;
		if (panel->LockWithTimeout(250000)!=B_OK) return false;
		panel->Show();
		panel->Unlock();
		// Cap the initial exposure wait independently of the stream budget.
		const Clock initial=system_time()+2000000;
		while (system_time()<initial && system_time()<deadline) {
			if (panel->LockWithTimeout(250000)!=B_OK) return false;
			const bool ready=view->drawn;
			const bool ok=!ready || view->check(area);
			panel->Unlock();
			if (ready) return ok;
			snooze(1000);
		}
		return false;
	}
	bool close() {
		if (!panel) return true;
		if (running && panel->LockWithTimeout(250000)!=B_OK) return false;
		const bool ok=!view || !view->exposed;
		panel->Quit();
		panel=nullptr;
		return ok;
	}
	bool show(BBitmap& frame,Clock& sync) {
		if (panel->LockWithTimeout(250000)!=B_OK) return false;
		view->started=true;
		// VideoTarget retains the last bitmap. Detach it before updating
		// its storage. The window remains locked through DrawBitmapAsync,
		// Sync and readback. A refused presentation cannot pass via a
		// second DrawBitmap using the expected bytes.
		view->detach();
		memcpy(view->image.Bits(),frame.Bits(),bytes);
		view->SetBitmap(&view->image);
		view->Sync();
		sync=system_time();
		const bool ok=!view->IsOverlayActive() && view->check(area);
		panel->Unlock();
		return ok;
	}
	bool step(unsigned i,Clock& sync) {
		const n150_run::Scene scene(true);
		const auto op=scene.step(i);
		if (panel->LockWithTimeout(250000)!=B_OK) return false;
		view->started=true;
		const unsigned y=150+4*i;
		area=rect({0,y,scene.w,scene.h});
		panel->MoveTo(0,y);
		bool ok=!view->exposed && panel->Frame()==area;
		if (ok && op.kind==n150_run::Step::Copy) {
			const auto d=op.dst[0];
			view->CopyBits(rect({op.x,op.y,d.w,d.h}),rect(d));
		} else if (ok) {
			view->SetHighColor((op.color>>16)&255,(op.color>>8)&255,op.color&255,255);
			if (op.kind==n150_run::Step::Fill) view->FillRect(rect(op.dst[0]));
			else {
				BRegion region;
				for (unsigned j=0;j<op.count;++j) region.Include(rect(op.dst[j]));
				ok=region.CountRects()==int(op.count);
				if (ok) view->FillRegion(&region);
			}
		}
		view->Sync();
		sync=system_time();
		// The reference stays private. Compare the whole moving window
		// on each second step, while the video picture remains visible.
		if (ok) scene.cpu(view->words(),op);
		if (ok && i%2) ok=view->check(area);
		panel->Unlock();
		return ok;
	}
};

struct Stamp {
	Clock read,decoded,move,due,sync,checked,second,done;
	uint64_t hash;
};
enum class CloseResult { Clean, Exposed, Unresolved, TimedOut };
struct Session {
	Surface<DesktopView> desktop;
	Surface<MovieView> movie;
	Stamp stamps[frames]{};
	Clock start,deadline,origin=0;
	unsigned count=0,late=0;
	const char* phase="init";

	bool play(BMediaTrack& track) {
		phase="format";
		if (system_time()>=deadline || track.InitCheck()!=B_OK || track.CountFrames()<2)
			return false;
		// The supplier constructor negotiates and primes the first frame.
		// Calling DecodedFormat separately here would open the worker twice.
		status_t init=B_ERROR;
		MediaTrackVideoSupplier supplier(&track,0,init);
		if (init!=B_OK || supplier.CurrentFrame()!=0 || system_time()>=deadline) return false;
		ProxyVideoSupplier proxy;
		proxy.SetSupplier(&supplier);
		const auto& fmt=proxy.Format();
		const auto& d=fmt.u.raw_video.display;
		if (fmt.type!=B_MEDIA_RAW_VIDEO || d.format!=B_RGB32 || d.line_width!=width
			|| d.line_count!=height || d.bytes_per_row!=4*width) return false;

		phase="copy_open";
		if (copyPhase!=CopyPhase::Idle && copyPhase!=CopyPhase::Open) return false;
		BBitmap decoded(rect({0,0,width,height}),B_RGB32);
		if (!valid(decoded,width,height)) return false;
		const auto fill=[&](Observation& result) -> status_t {
			if (reading || supplier.CurrentFrame()!=int64(count)) return B_ERROR;
			bool cached=false;
			reading=&result;
			const auto rc=proxy.FillBuffer(count,decoded.Bits(),fmt.u.raw_video,true,cached);
			reading=nullptr;
			if (cached || result.calls!=1 || result.count<0) return B_ERROR;
			return rc;
		};
		for (;count<frames;++count) {
			phase="frame";
			Stamp& s=stamps[count];
			Observation observed{decoded.Bits()};
			const auto& h=observed.header;
			s.read=system_time();
			if (s.read<(count ? stamps[count-1].done:start) || s.read>=deadline
				|| fill(observed)!=B_OK || observed.count!=1
				|| supplier.CurrentFrame()!=int64(count+1) || supplier.Position()!=h.start_time
				|| h.type!=B_MEDIA_RAW_VIDEO || h.size_used!=bytes || h.start_time!=pts[count]
				|| h.u.raw_video.display_line_width!=width || h.u.raw_video.display_line_count!=height
				|| h.u.raw_video.bytes_per_row!=4*width) return false;
			s.decoded=system_time();
			if (s.decoded<s.read || s.decoded>=deadline) return false;
			if (!count) origin=s.decoded+10000;
			s.due=origin+h.start_time;
			const auto* color=static_cast<const uint32_t*>(decoded.Bits());
			s.hash=UINT64_C(14695981039346656037);
			bool varied=false;
			for (unsigned j=0;j<pixels;++j) {
				varied|=((color[j]^color[0])&0xffffff)!=0;
				for (unsigned k=0;k<24;k+=8) {
					s.hash^=(color[j]>>k)&255;
					s.hash*=UINT64_C(1099511628211);
				}
			}
			if (!varied) return false;
			for (unsigned j=0;j<count;++j) if (s.hash==stamps[j].hash) return false;
			phase="desktop";
			if (!desktop.step(count*2,s.move) || s.move<s.decoded || !waitUntil(s.due,deadline))
				return false;
			phase="video";
			if (!movie.show(decoded,s.sync) || s.sync<s.due || s.sync<s.move) return false;
			s.checked=system_time();
			if (s.checked<s.sync || !waitUntil(s.due+16667,deadline)) return false;
			if (s.sync-s.due>33333) ++late;
			phase="desktop_rgb";
			if (!desktop.step(count*2+1,s.second) || s.second<s.checked) return false;
			s.done=system_time();
			if (s.done<s.second || s.done>=deadline) return false;
		}
		phase="eof";
		Observation last{decoded.Bits()};
		return fill(last)==B_LAST_BUFFER_ERROR && !last.count
			&& supplier.CurrentFrame()==int64(frames);
	}

	bool stream() {
		phase="source";
		entry_ref ref;
		if (get_ref_for_path("/boot/system/data/n150-test/h264-ip.mkv",&ref)!=B_OK) return false;
		BMediaFile media(&ref,B_MEDIA_FILE_NO_READ_AHEAD);
		if (media.InitCheck()!=B_OK || media.CountTracks()!=1 || system_time()>=deadline) return false;
		BMediaTrack* track=media.TrackAt(0);
		if (!track) return false;
		const bool ok=play(*track);
		if (media.ReleaseTrack(track)!=B_OK) { phase="release"; return false; }
		if (ok && copyPhase!=CopyPhase::Idle && copyPhase!=CopyPhase::Closed) {
			phase="copy_close";
			return false;
		}
		return ok;
	}

	// LockWithTimeout bounds acquiring a window lock, not Quit() or the
	// app_server work performed during destruction. Keep both windows and
	// this stack alive on an uncertain teardown; the disposable suite
	// process terminates without running their destructors in that case.
	CloseResult close() {
		// An unstarted BWindow still has its constructor-thread lock. Never
		// transfer it to a cleanup thread that cannot own that lock.
		if ((movie.panel && !movie.running) || (desktop.panel && !desktop.running))
			return CloseResult::Unresolved;
		const Clock begin=system_time();
		constexpr Clock budget=4000000;
		if (begin<0 || begin>INT64_MAX-budget) return CloseResult::Unresolved;
		const Clock end=begin+budget;
		const thread_id task=spawn_thread(closeEntry,"N150 mixed close",B_NORMAL_PRIORITY,this);
		if (task<B_OK || resume_thread(task)!=B_OK) return CloseResult::Unresolved;
		status_t status=B_ERROR,rc;
		do rc=wait_for_thread_etc(task,B_ABSOLUTE_TIMEOUT,end,&status);
		while (rc==B_INTERRUPTED && system_time()<end);
		if (rc==B_TIMED_OUT || rc==B_INTERRUPTED) return CloseResult::TimedOut;
		if (rc!=B_OK || status<0 || status>1) return CloseResult::Unresolved;
		return status ? CloseResult::Exposed:CloseResult::Clean;
	}

	static int32 closeEntry(void* context) {
		auto& session=*static_cast<Session*>(context);
		const bool videoClosed=session.movie.close();
		const bool deskClosed=session.desktop.close();
		// Only the cleanup thread evaluates its pointers. A false result
		// may mean exposure (already closed) or a failed lock (still live).
		if (session.movie.panel || session.desktop.panel) return B_ERROR;
		return videoClosed && deskClosed ? 0:1;
	}

	int run(bool copy) {
		start=system_time();
		if (start<0 || start>INT64_MAX-2*timeout) return 1;
		deadline=start+timeout;
		phase="windows";
		const bool ok=desktop.open(rect({0,120,960,640}),"N150 Desktop",deadline)
			&& movie.open(rect({1216,320,width,height}),"N150 H.264",deadline)
			&& system_time()<deadline && stream();
		const CloseResult closed=close();
		if (closed==CloseResult::Unresolved || closed==CloseResult::TimedOut) {
			fprintf(stderr,"N150_PLAYER_BLOCKED phase=close frames=%u closed=0 timeout=%u\n",
				count,unsigned(closed==CloseResult::TimedOut));
			fflush(stderr);
			_exit(1);
		}
		const auto end=system_time();
		if (!ok || closed==CloseResult::Exposed || end>=deadline || end<stamps[frames-1].done) {
			fprintf(stderr,"N150_PLAYER_BLOCKED phase=%s frames=%u closed=1 timeout=%u\n",
				phase,count,unsigned(end>=deadline));
			return 1;
		}
		for (unsigned i=0;i<frames;++i) {
			const auto& s=stamps[i];
			if (printf("N150_PLAYER_FRAME n=%u pts_us=%lld read_us=%lld decoded_us=%lld "
				"move_us=%lld due_us=%lld sync_us=%lld checked_us=%lld second_us=%lld "
				"done_us=%lld bgr_fnv64=%016llx\n",i,(long long)pts[i],(long long)s.read,
				(long long)s.decoded,(long long)s.move,(long long)s.due,(long long)s.sync,
				(long long)s.checked,(long long)s.second,(long long)s.done,
				(unsigned long long)s.hash)<0) return 1;
		}
		return printf("N150_PLAYER_WINDOW clip=h264-ip request=%s frames=8 eof=1 release=1 closed=1 "
			"moves=16 copies=8 fills=4 batches=4 video_rgb=294912 desktop_rgb=4915200 bad_rgb=0 "
			"late=%u begin_us=%lld end_us=%lld scanout=UNMEASURED hardware_verdict=NONE\n",
			copy ? "avc-copy":"cpu",late,(long long)start,(long long)end)>0 && !fflush(stdout) ? 0:1;
	}
};

inline int run(const char* mode)
{
	if (!mode || (strcmp(mode,"cpu") && strcmp(mode,"avc-copy"))) return 2;
	const bool copy=!strcmp(mode,"avc-copy");
	if (getuid()!=geteuid() || getgid()!=getegid() || unsetenv("RENKU_N150_VAAPI_DEVICE")
		|| setenv("WAVE511_DISABLE","1",1) || (copy ? setenv("RENKU_N150_PRIVATE_VA",
			"renku-ip-copy",1):unsetenv("RENKU_N150_PRIVATE_VA"))) return 1;
	status_t status=B_ERROR;
	BApplication app("application/x-vnd.RenkuOS-N150Player",&status);
	if (status!=B_OK || app.InitCheck()!=B_OK) return 1;
	BScreen screen;
	if (!screen.IsValid() || screen.Frame()!=BRect(0,0,1919,1199)
		|| !BMediaRoster::IsRunning()) {
		fprintf(stderr,"N150_PLAYER_BLOCKED phase=screen_or_roster frames=0 closed=1 timeout=0\n");
		return 1;
	}
	if (copy) copyPhase=CopyPhase::Ready;
	Session session;
	return session.run(copy);
}
}
