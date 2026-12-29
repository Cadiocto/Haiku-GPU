// SPDX-License-Identifier: MIT
// Linux test surface. The command receiver uses an independent source
// snapshot for overlapping copies. No app_server, panel or device involved.
#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>
#include <cstdlib>
using int32=int32_t;
using team_id=int32;
using bigtime_t=int64_t;
struct BRect {
	int l,t,r,b;
	BRect(int x=0,int y=0,int a=-1,int c=-1):l(x),t(y),r(a),b(c) {}
	bool operator!=(const BRect& q) const { return l!=q.l || t!=q.t || r!=q.r || b!=q.b; }
	int IntegerWidth() const { return r-l; }
	int IntegerHeight() const { return b-t; }
	bool Contains(BRect q) const { return q.l>=l && q.t>=t && q.r<=r && q.b<=b; }
};
enum { B_OK=0,B_TEAM_USAGE_SELF,B_TIMING_INTERLACED,B_FOLLOW_NONE,B_WILL_DRAW,
	B_PULSE_NEEDED,B_RGB32,B_TRANSPARENT_COLOR,B_OP_COPY,B_CURRENT_TEAM,
	B_QUIT_REQUESTED,B_NO_BORDER_WINDOW_LOOK,B_NORMAL_WINDOW_FEEL,
	B_NOT_RESIZABLE,B_NOT_ZOOMABLE,B_CLOSE_ON_ESCAPE,B_QUIT_ON_WINDOW_CLOSE };
struct team_info { char name[16]="app_server"; team_id team=101; };
struct team_usage_info { int64_t user_time,kernel_time; };
static int64_t tick=0;
static int get_team_usage_info(int team,int,team_usage_info* t) {
	assert(team==B_CURRENT_TEAM || team==101);
	t->user_time=tick/(team==101 ? 4:8);
	t->kernel_time=tick/32;
	return B_OK;
}
static int get_next_team_info(int* index,team_info*) { return (*index)++ ? -1:B_OK; }
static int64_t system_time() { return tick; }
struct display_mode {
	struct { uint32_t pixel_clock=144000; uint16_t h_total=2000,v_total=1200;
		uint16_t h_display=1920,v_display=1200; unsigned flags=0; } timing;
};
struct BBitmap {
	int w;
	std::vector<uint32_t> data;
	BBitmap(BRect b,int):w(b.IntegerWidth()+1),data(w*(b.IntegerHeight()+1)) {}
	int InitCheck() const { return B_OK; }
	void* Bits() const { return (void*)data.data(); }
	int BytesPerRow() const { return 4*w; }
	size_t BitsLength() const { return data.size()*4; }
};
struct BRegion {
	std::vector<BRect> spans;
	void Include(BRect r) { spans.push_back(r); }
	int CountRects() const { return spans.size(); }
};
static std::vector<uint32_t> pixels;
static unsigned width;
struct BWindow;
static BWindow* current;
struct BView {
	uint32_t color=0;
	BView(BRect b,const char*,int,int) { width=b.IntegerWidth()+1; }
	virtual ~BView()=default;
	virtual void Draw(BRect) {}
	virtual void Pulse()=0;
	BWindow* Window() { return current; }
	void SetViewColor(int) {}
	void SetDrawingMode(int mode) { assert(mode==B_OP_COPY); }
	void SetHighColor(uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
		color=(uint32_t(a)<<24)|(uint32_t(r)<<16)|(uint32_t(g)<<8)|b;
	}
	void DrawBitmap(BBitmap* bitmap) { pixels=bitmap->data; }
	void DrawBitmapAsync(BBitmap* b,BRect src,BRect dst) {
		assert(!(src!=dst));
		for (int y=dst.t;y<=dst.b;++y) {
			auto offset=y*width+dst.l;
			std::copy_n(b->data.begin()+offset,dst.r-dst.l+1,pixels.begin()+offset);
		}
		tick+=150;
	}
	void FillRect(BRect r) {
		for (int y=r.t;y<=r.b;++y)
			std::fill_n(pixels.begin()+y*width+r.l,r.r-r.l+1,color);
	}
	void FillRegion(BRegion* region) { for (auto r:region->spans) FillRect(r); }
	void CopyBits(BRect src,BRect dst) {
		const auto frozen=pixels;
		for (int dy=0;dy<=dst.IntegerHeight();++dy)
			std::copy_n(frozen.begin()+(src.t+dy)*width+src.l,src.r-src.l+1,
				pixels.begin()+(dst.t+dy)*width+dst.l);
		tick+=300;
	}
	void Sync() { tick+=500; }
};
struct BWindow {
	BRect frame;
	bool done=false;
	BView* view=nullptr;
	BWindow(BRect b,const char*,int,int,int):frame(b) { current=this; }
	void AddChild(BView* v) { view=v; }
	void MoveTo(int x,int y) { frame={x,y,x+frame.IntegerWidth(),y+frame.IntegerHeight()}; }
	void SetPulseRate(bigtime_t rate) { assert(rate==16667 || rate==150000); }
	void Show() { view->Draw(frame); }
	BRect Frame() const { return frame; }
	void PostMessage(int what) { assert(what==B_QUIT_REQUESTED); done=true; }
	void Quit() { delete view; delete this; current=nullptr; }
};
struct BApplication {
	explicit BApplication(const char*,int32* status=nullptr) { if (status) *status=B_OK; }
	int InitCheck() const { return B_OK; }
	void Run() {
		for (int i=1;i<=5000 && !current->done;++i) {
			tick=16667*i;
			current->view->Pulse();
		}
		assert(current->done);
		current->Quit();
	}
};
struct BScreen {
	explicit BScreen(BWindow* =nullptr) {}
	bool IsValid() { return true; }
	int GetMode(display_mode*) { return B_OK; }
	BRect Frame() { return {0,0,1919,1199}; }
	int ReadBitmap(BBitmap* b,bool cursor,BRect* area) {
		assert(!cursor && !(current->Frame()!=*area));
		b->data=pixels;
		if (getenv("CORRUPT_DESKTOP")) b->data.back()^=1;
		return B_OK;
	}
};
