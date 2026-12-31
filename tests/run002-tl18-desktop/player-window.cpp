// SPDX-License-Identifier: MIT
// Host-only Media Kit and window model. Input is FFmpeg's BGRA output
// from the Live Matroska file. Draw operations use independent storage.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>
#include <unistd.h>
#define N150_DIRECT_PRODUCER 1
#include "N150DirectSlot.h"
using uint8=uint8_t;
using uint32=uint32_t;
using std::nothrow;
using Clock=int64_t;
using bigtime_t=Clock;
using int64=Clock;
using status_t=int;
using int32=int32_t;
using thread_id=int;
enum { B_NO_MEMORY=-10, B_NO_INIT=-9, B_BAD_VALUE=-8, B_TIMED_OUT=-7 };
enum { B_OK=0, B_ERROR=-1, B_INTERRUPTED=-2, B_LAST_BUFFER_ERROR=-3,
	B_RGB32=1, B_MEDIA_RAW_VIDEO, B_MEDIA_FILE_NO_READ_AHEAD, B_FOLLOW_NONE, B_WILL_DRAW,
	B_TRANSPARENT_COLOR, B_OP_COPY, B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
	B_NOT_RESIZABLE, B_NOT_CLOSABLE, B_NOT_ZOOMABLE, B_AVOID_FOCUS,
	B_NORMAL_PRIORITY, B_ABSOLUTE_TIMEOUT };
static Clock now=200000;
static unsigned locks=0,panels=0,moves=0,released=0,reads=0,checks=0;
static const char* fault;
static bool bad(const char* type) { return !strcmp(type,fault); }
static Clock system_time() { return now; }
static int snooze(Clock us) { assert(!locks); now+=us; return 0; }
// Host thread and accelerated timeout model for the exact combined
// Session cleanup. The blocked Quit never returns before the watchdog.
static std::thread cleanup;
static std::atomic<bool> inQuit{false};
static int32(*closeTask)(void*)=nullptr;
static void* closeContext=nullptr;
static status_t closeStatus=B_ERROR;
static unsigned closeWaits=0;
[[maybe_unused]] static thread_id spawn_thread(int32(*fn)(void*),const char* name,int priority,void* context) {
	assert(!strcmp(name,"N150 mixed close") && priority==B_NORMAL_PRIORITY && !cleanup.joinable());
	if (bad("close-spawn")) return B_ERROR;
	closeTask=fn;closeContext=context;return 71;
}
[[maybe_unused]] static status_t resume_thread(thread_id task) {
	assert(task==71 && closeTask && closeContext);
	if (bad("close-resume")) return B_ERROR;
	cleanup=std::thread([]{closeStatus=closeTask(closeContext);});
	return B_OK;
}
[[maybe_unused]] static status_t wait_for_thread_etc(thread_id task,int flags,Clock deadline,status_t* result) {
	assert(task==71 && flags==B_ABSOLUTE_TIMEOUT && deadline-now<=4000000 && deadline>now);
	if (bad("close-interrupt") && !closeWaits++) return B_INTERRUPTED;
	if (bad("close-hang")) {
		for (unsigned n=0;n<100 && !inQuit.load();++n)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		assert(inQuit.load());
		fprintf(stderr,"MIXED_CLOSE_MODEL blocked_quit=1 owner_live=1\n");
		return B_TIMED_OUT;
	}
	cleanup.join();
	*result=closeStatus;
	return B_OK;
}

struct BRect {
	int x=0,y=0,r=0,b=0;
	BRect()=default;
	BRect(int a,int d,int e,int f):x(a),y(d),r(e),b(f) {}
	int IntegerWidth() const { return r-x; }
	int IntegerHeight() const { return b-y; }
	bool operator!=(const BRect& a) const { return x!=a.x || y!=a.y || r!=a.r || b!=a.b; }
	bool operator==(const BRect& a) const { return !(*this!=a); }
	bool Contains(BRect a) const { return x<=a.x && y<=a.y && r>=a.r && b>=a.b; }
};
struct BBitmap {
	unsigned w;
	std::vector<uint32_t> data;
	BBitmap(BRect bounds,int):w(bounds.r+1),data(w*(bounds.b+1)) {}
	int InitCheck() const { return 0; }
	int BytesPerRow() const { return int(w*4); }
	size_t BitsLength() const { return data.size()*4; }
	void* Bits() { return data.data(); }
};
struct BRegion {
	std::vector<BRect> rects;
	void Include(BRect a) { rects.push_back(a); }
	int CountRects() const { return int(rects.size()); }
};
struct BWindow;
struct BView {
	BWindow* window=nullptr;
	BBitmap screen;
	uint32_t color=0;
	BView(BRect b,const char*,int,int):screen(b,B_RGB32) {}
	virtual ~BView()=default;
	virtual void Draw(BRect)=0;
	void SetViewColor(int) {}
	BWindow* Window() { return window; }
	void SetDrawingMode(int mode) { assert(mode==B_OP_COPY); }
	void SetHighColor(int r,int g,int b,int) { color=(r<<16)|(g<<8)|b; }
	void DrawBitmap(BBitmap* image) { assert(locks==1); screen.data=image->data; }
	void CopyBits(BRect from,BRect to) {
		const auto previous=screen.data;
		if (bad("stale-scroll")) return;
		for (int y=0;y<=to.IntegerHeight();++y)
			std::copy_n(&previous[(from.y+y)*screen.w+from.x],to.IntegerWidth()+1,
				&screen.data[(to.y+y)*screen.w+to.x]);
	}
	void FillRect(BRect a) {
		for (int y=a.y;y<=a.b;++y)
			std::fill_n(&screen.data[y*screen.w+a.x],a.IntegerWidth()+1,color);
	}
	void FillRegion(BRegion* region) {
		for (auto r:region->rects) if (!bad("batch")) FillRect(r);
	}
	void Sync() { assert(locks==1); now+=bad("late") ? 19000:650; }
};
static unsigned published=0;
struct VideoView : BView {
	const BBitmap* retained=nullptr;
	VideoView(BRect b,const char* name,int mode):BView(b,name,mode,B_WILL_DRAW) {}
	~VideoView() override { assert(!retained); }
	void SetBitmap(const BBitmap* image) {
		if (image) {
			assert(!retained && locks==1 && image->w==256 && image->data.size()==256*144);
			++published;
			if (!bad("dropped")) screen.data=image->data;
		}
		retained=image;
	}
	bool IsOverlayActive() const { return bad("overlay"); }
};
struct BWindow {
	BRect frame;
	bool visible=false;
	BView* view=nullptr;
	BWindow(BRect a,const char*,int,int,int):frame(a) { ++panels; }
	virtual ~BWindow() { --panels; delete view; }
	virtual bool QuitRequested()=0;
	BRect Frame() const { return frame; }
	BRect Bounds() const { return {0,0,frame.IntegerWidth(),frame.IntegerHeight()}; }
	void AddChild(BView* child) { view=child; view->window=this; }
	int Run() { return bad("close-unstarted") ? B_ERROR:1; }
	int LockWithTimeout(int) {
		if (bad("lock") && reads==2 && moves==2) { fault="failed-lock"; return -1; }
		if (bad("close-lock") && reads==9) return B_TIMED_OUT;
		assert(!locks); ++locks; return 0;
	}
	void Unlock() { assert(locks==1); --locks; }
	void Quit() {
		if (bad("close-hang")) {
			inQuit.store(true);
			std::this_thread::sleep_for(std::chrono::seconds(30));
		}
		Unlock(); delete this;
	}
	void Show() { visible=true; view->Draw(Bounds()); }
	bool IsHidden() const { return !visible || (reads>1 && bad("hidden")); }
	void MoveTo(int x,int y) {
		assert(locks==1 && visible);
		++moves;
		frame={x,y,x+frame.IntegerWidth(),y+frame.IntegerHeight()};
		if (bad("exposure")) view->Draw(Bounds());
		if (bad("position")) ++frame.r;
	}
};
struct BScreen {
	BWindow* window;
	explicit BScreen(BWindow* target=nullptr):window(target) {}
	bool IsValid() const { return true; }
	BRect Frame() const { return bad("portrait") ? BRect(0,0,1199,1919):BRect(0,0,1919,1199); }
	int ReadBitmap(BBitmap* image,bool cursor,BRect* area) {
		assert(!cursor && locks==1 && *area==window->Frame());
		++checks;
		image->data=window->view->screen.data;
		if (reads>=3 && bad(image->w==256 ? "video":"desktop")) image->data.back()^=1;
		now+=500;
		return bad("readback") ? -1:0;
	}
};
struct BApplication {
	BApplication(const char* signature,int* status) {
		assert(!strcmp(signature,"application/x-vnd.RenkuOS-N150Player"));
		*status=0;
	}
	int InitCheck() const { return 0; }
};
struct BMediaRoster { static bool IsRunning() { return !bad("roster"); } };
struct entry_ref {};
static int get_ref_for_path(const char* name,entry_ref*) {
	assert(!strcmp(name,"/boot/system/data/n150-test/h264-ip.mkv"));
	return bad("path") ? -1:0;
}
struct media_video_display_info { unsigned format,line_width,line_count,bytes_per_row; };
struct media_raw_video_format { media_video_display_info display; };
struct media_format {
	int type;
	struct { media_raw_video_format raw_video; } u;
};
struct media_header {
	int type;
	size_t size_used;
	Clock start_time;
	struct { struct { unsigned display_line_width,display_line_count,bytes_per_row; } raw_video; } u;
};
namespace n150_player {
extern "C" int n150_player_copy_v1(unsigned,int64_t,uint64_t,uint64_t);
}
using n150_player::n150_player_copy_v1;
struct BMediaTrack {
	int64 position=0;
	int64 CountFrames() const { return bad("single") ? 1:8; }
	int64 CurrentFrame() const { return position; }
	int InitCheck() const { return 0; }
	int DecodedFormat(media_format* fmt) {
		assert(!locks && fmt->type==B_MEDIA_RAW_VIDEO && fmt->u.raw_video.display.format==B_RGB32);
		if (getenv("EXPECT_COPY") && !bad("cpu-fallback")) {
			assert(n150_player_copy_v1(0,0,0,0));
			assert(n150_player_copy_v1(1,2147483646,0,0));
			if (bad("reopen")) assert(!n150_player_copy_v1(0,0,0,0));
		}
		if (bad("format")) ++fmt->u.raw_video.display.bytes_per_row;
		return 0;
	}
	int ReadFrames(void* data,int64* n,media_header* h) {
		assert(!locks && *n==1 && panels==2 && reads<=8);
		*h={};
		const unsigned i=reads++;
		if (i==8 || (i==2 && bad("short"))) {
			*n=bad("eof-count") ? 1:0;
			return bad("eof") ? B_ERROR:B_LAST_BUFFER_ERROR;
		}
		h->type=B_MEDIA_RAW_VIDEO;
		h->size_used=256*144*4;
		h->u.raw_video={256,144,1024};
		h->start_time=1000*((100*i+1)/3);
		if (bad("pts")) ++h->start_time;
		if (bad("shape")) ++h->u.raw_video.bytes_per_row;
		assert(fread(data,1,h->size_used,stdin)==h->size_used);
		if (bad("blank")) memset(data,0,h->size_used);
		if (bad("size")) --h->size_used;
		if (bad("count")) *n=0;
		now+=bad("timeout") ? 10000000:350;
		position+=bad("position-drift") ? 2:1;
		return bad("decode") ? B_ERROR:B_OK;
	}
};
struct BMediaFile {
	BMediaTrack track;
	BMediaFile(entry_ref*,int flags) {
		assert(!locks && flags==B_MEDIA_FILE_NO_READ_AHEAD && panels==2);
		assert(!getenv("RENKU_N150_VAAPI_DEVICE") && !strcmp(getenv("WAVE511_DISABLE"),"1"));
		const auto* mode=getenv("RENKU_N150_PRIVATE_VA");
		if (getenv("EXPECT_COPY")) assert(mode && !strcmp(mode,"renku-ip-copy"));
		else assert(!mode);
	}
	int InitCheck() const { return 0; }
	int CountTracks() const { return bad("tracks") ? 2:1; }
	BMediaTrack* TrackAt(int i) { assert(!i); return &track; }
	int ReleaseTrack(BMediaTrack* t) {
		assert(!locks && t==&track);
		if (getenv("EXPECT_COPY") && !bad("cpu-fallback") && !bad("reopen") && !bad("no-close")) {
			const auto close=n150_player_copy_v1(bad("child-failed") ? 3:2,
				bad("pid") ? 2147483645:2147483646,bad("missing") ? 7:8,
				bad("bytes") ? 442367:442368);
			assert(bool(close)==bad("ok"));
		}
		++released;
		return bad("release") ? B_ERROR:B_OK;
	}
};
static unsigned min_c(unsigned a,unsigned b) { return std::min(a,b); }
static void clear_uncovered(uint8*,const media_video_display_info& out,const media_video_display_info& in)
{
	assert(out.bytes_per_row==in.bytes_per_row && out.line_count==in.line_count);
}
struct MediaTrackVideoSupplier {
	BMediaTrack* fVideoTrack;
	media_format fFormat{B_MEDIA_RAW_VIDEO,{{{B_RGB32,256,144,1024}}}};
	int64 fCurrentFrame=0,fPerformanceTime=0;
	uint8* fCachedFrame=nullptr;
	uint8* fFitBuffer=nullptr;
	size_t fCachedFrameSize=0,fFitBufferSize=0;
	MediaTrackVideoSupplier(BMediaTrack* track,int index,status_t& status):fVideoTrack(track) {
		assert(!index);
		status=track->DecodedFormat(&fFormat);
	}
	int64 CurrentFrame() const { return fCurrentFrame; }
	int64 Position() const { return fPerformanceTime; }
	status_t _SwitchFormat(unsigned,unsigned) { abort(); }
	status_t SeekToFrame(int64*) { abort(); }
	status_t ReadFrame(void*,bigtime_t*,const media_raw_video_format&,bool&);
};
struct BAutolock { explicit BAutolock(int) {} };
struct ProxyVideoSupplier {
	MediaTrackVideoSupplier* fSupplier=nullptr;
	int fSupplierLock=0;
	bigtime_t fProcessingLatency=0;
	void SetSupplier(MediaTrackVideoSupplier* s) { fSupplier=s; }
	const media_format& Format() const { return fSupplier->fFormat; }
	status_t FillBuffer(int64,void*,const media_raw_video_format&,bool,bool&);
};
#include "supplier.inc"
#include "N150PlayerWindow.h"

int main(int argc,char** argv)
{
	assert(argc==3);
	fault=argv[2];
	const int rc=n150_player::run(argv[1]);
	assert(!locks && !panels && released<=1);
	if (reads) assert(released);
	if (!rc) assert(released==1 && moves==16 && reads==9 && checks==18 && published==8);
	return rc;
}
