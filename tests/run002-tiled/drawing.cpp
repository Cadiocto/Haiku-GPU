// SPDX-License-Identifier: MIT
// Real patched drawing methods, desktop queue, ioctl driver and CopyJob.
// The OS objects, service, physical device and clock for READY polling are fixtures.
#include "N150TiledRenderer.h"
#include "GraphicsDefs.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
constexpr int B_RGBA32=3;
int64_t sample=1;
int64_t system_time() { return sample; }
struct BRect {
	float left,top,right,bottom;
	BRect(float l=0,float t=0,float r=-1,float b=-1):left(l),top(t),right(r),bottom(b){}
	bool IsValid() const { return left<=right && top<=bottom; }
	BRect operator&(const BRect& r) const {
		return {std::max(left,r.left),std::max(top,r.top),
			std::min(right,r.right),std::min(bottom,r.bottom)};
	}
	bool Intersects(BRect r) const { return (*this&r).IsValid(); }
	void OffsetBy(float x,float y) { left+=x; right+=x; top+=y; bottom+=y; }
	int32 IntegerWidth() const { return int32(std::ceil(right-left)); }
	int32 IntegerHeight() const { return int32(std::ceil(bottom-top)); }
};
struct BRegion {
	BRect clip{9,7,78,40};
	int pieces=1;
	int CountRects() const { return pieces; }
	BRect RectAt(int n) const { assert(n==0); return clip; }
};
struct RenderingBuffer {
	uint32 w,h;
	int format;
	std::vector<uint32> data=std::vector<uint32>(1920*1200,0x45392149);
	uint32 Width() const { return w; }
	uint32 Height() const { return h; }
	uint32 BytesPerRow() const { return w*4; }
	size_t BitsLength() const { return data.size()*4; }
	void* Bits() { return data.data(); }
	int ColorSpace() const { return format; }
};
struct Lock { bool held=false,fail=false; };
struct BAutolock {
	Lock& lock;
	explicit BAutolock(Lock& l):lock(l) { assert(!lock.held); lock.held=!lock.fail; }
	bool IsLocked() const { return lock.held; }
	~BAutolock() { lock.held=false; }
};
struct AccelerantHWInterface {
	Lock fFloatingOverlaysLock;
	bool fFlipping=false;
	unsigned fRotation=90;
	uint64_t fDesktopGeneration=1;
	n150_render::DesktopQueue fDesktopQueue;
	RenderingBuffer back{1920,1200,B_RGBA32},front{1200,1920,B_RGB32};
	RenderingBuffer* BackBuffer() { return &back; }
	RenderingBuffer* DrawingBuffer() { return &back; }
	RenderingBuffer* FrontBuffer() { return &front; }
	bool TryDesktopBlt(RenderingBuffer*,const BRect&,int32,int32,const rgb_color*);
};
struct Painter {
	BRegion region;
	bool identity=true;
	unsigned stock=0;
	bool IsIdentityTransform() const { return identity; }
	const BRegion* ClippingRegion() const { return &region; }
	BRect Bounds() const { return {0,0,1919,1199}; }
	BRect ClipRect(BRect r) const {
		BRect aligned{std::floor(r.left),std::floor(r.top),std::ceil(r.right),std::ceil(r.bottom)};
		return aligned&Bounds()&region.clip;
	}
	void FillRect(BRect,const rgb_color&) { ++stock; }
	void SetRendererOffset(int32,int32) {}
};
struct DrawingEngine {
	Painter* fPainter;
	AccelerantHWInterface* fGraphicsCard;
	mutable unsigned stock=0;
	unsigned dirty=0;
	bool fHasRendererOffset=false;
	bool GetSingleClippedFillRect(const BRect&,const BRect&,BRect&) const;
	void FillRect(BRect,const rgb_color&);
	BRect CopyRect(BRect,int32,int32) const;
	void SetRendererOffset(int32,int32);
	void _CopyRect(uint8*,uint32,uint32,uint32,int32,int32) const { ++stock; }
};
struct DrawTransaction {
	DrawingEngine* engine;
	BRect area;
	DrawTransaction(DrawingEngine* e,BRect r):engine(e),area(r){}
	bool IsDirty() const { return area.IsValid(); }
	~DrawTransaction() { if (IsDirty()) ++engine->dirty; }
};
void make_rect_valid(BRect& r)
{
	if (r.left>r.right) std::swap(r.left,r.right);
	if (r.top>r.bottom) std::swap(r.top,r.bottom);
}
#define ASSERT_PARALLEL_LOCKED() ((void)0)
#include "drawing.inc"
#undef ASSERT_PARALLEL_LOCKED
}

void testDesktopDrawing(bool& waiting,bool& loseAck,bool& unknown,const unsigned& opens,
	const unsigned& allocations,const unsigned& attempts)
{
	using namespace n150_render;
	AccelerantHWInterface hw;
	Painter painter;
	DrawingEngine engine{&painter,&hw};
	auto& queue=hw.fDesktopQueue;
	const auto start=attempts,slots=allocations,prior=opens;
	const BRect full{0,0,1919,1199};
	const rgb_color color{0x21,0x43,0x65,0x87};
	auto expected=hw.back.data;
	// Ineligible operations must leave both device and buffer alone.
	BRect clipped;
	engine.SetRendererOffset(8,8);
	assert(!engine.GetSingleClippedFillRect({16,16,23,23},full,clipped));
	engine.FillRect(full,color);
	engine.CopyRect(full,1,1);
	engine.SetRendererOffset(0,0);
	painter.identity=false;
	engine.FillRect(full,color);
	painter.identity=true;
	painter.region.pieces=2;
	engine.FillRect(full,color);
	painter.region.pieces=1;
	assert(!hw.TryDesktopBlt(&hw.back,{10.25f,8,11,12},0,0,&color));
	engine.CopyRect({10.25f,8,11,12},1,2);
	hw.fFloatingOverlaysLock.fail=true;
	engine.FillRect(full,color);
	hw.fFloatingOverlaysLock.fail=false;
	hw.fFlipping=true;
	engine.FillRect(full,color);
	hw.fFlipping=false;
	assert(!engine.CopyRect({-4096,0,4096,8},1920,0).IsValid());
	assert(!engine.CopyRect({-4096,0,4096,8},0,INT32_MIN).IsValid());
	assert(!hw.TryDesktopBlt(&hw.front,full,0,0,&color));
	assert(!hw.TryDesktopBlt(&hw.back,{0,0,NAN,9},0,0,&color));
	assert(!hw.TryDesktopBlt(&hw.back,full,INT32_MAX,0,nullptr));
	assert(painter.stock==5 && engine.stock==2 && opens==prior && hw.back.data==expected);
	waiting=true;
	engine.FillRect(full,color);
	waiting=false;
	sample+=999999;
	engine.FillRect(full,color);
	assert(opens==prior+1 && allocations==slots && attempts==start
		&& painter.stock==7 && !queue.counts().backendFailures);
	++sample;
	engine.FillRect(full,color);
	for (int y=7;y<=40;++y) for (int x=9;x<=78;++x) expected[y*1920+x]=0x87214365;
	assert(engine.dirty==8 && painter.stock==7 && hw.back.data==expected && queue.active());
	assert(queue.counts().verifiedPixels==2048 && queue.counts().cpuPixels==332
		&& queue.traffic().replicatedTiles==3 && attempts==start+1);
	DesktopQueue::Ticket ticket;
	const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
	assert(!queue.begin(logical,1,ticket) && !queue.open());
	const auto scroll=[&] {
		const auto before=expected;
		for (int y=0;y<45;++y) for (int x=0;x<97;++x)
			expected[(y+6)*1920+x+4]=before[y*1920+x];
		BRect touched=engine.CopyRect({-3,-5,96,44},4,6);
		assert(touched.right==100 && touched.bottom==50 && engine.stock==2);
		assert(hw.back.data==expected);
	};
	scroll();
	assert(attempts==start+5 && opens==prior+2 && allocations==slots+2);
	const Rect changed{0,0,101,51};
	DesktopQueue::Receipt frame{};
	auto present=[&] {
		assert(queue.presentCompleted(logical,front,hw.fRotation,hw.fDesktopGeneration,
			{hw.fDesktopGeneration,true},&changed,1,frame)==DesktopQueue::Transfer::Published);
		assert(frame.pixels==101*51);
	};
	present();
	for (int y=0;y<51;++y) for (int x=0;x<101;++x)
		assert(hw.front.data[x*1200+1199-y]==expected[y*1920+x]);
	hw.fRotation=270;
	assert(!hw.TryDesktopBlt(&hw.back,full,0,0,&color) && attempts==start+5);
	++hw.fDesktopGeneration;
	// Time command plus completed-region transfer, excluding reference checks.
	// These are host observations. No vblank counter or target GPU is present.
	using Clock=std::chrono::steady_clock;
	std::vector<int64_t> us;
	unsigned late=0;
	for (int n=0;n<40;++n) {
		const auto t=Clock::now();
		engine.FillRect({10,8,73,39},color);
		engine.CopyRect({10,8,73,39},-3,2);
		present();
		auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();
		us.push_back(elapsed);
		late+=elapsed>16667;
	}
	std::sort(us.begin(),us.end());
	printf("TL13 host model, 40 Fill+Copy+270 presents, us p50=%lld p95=%lld max=%lld above 16667us=%u\n",
		(long long)us[19],(long long)us[37],(long long)us.back(),late);
	assert(queue.active() && attempts==start+85 && queue.counts().verifiedTiles==85);
	for (int y=8;y<=39;++y) for (int x=10;x<=73;++x) expected[y*1920+x]=0x87214365;
	for (int y=10;y<=41;++y) for (int x=7;x<=70;++x) expected[y*1920+x]=0x87214365;
	assert(hw.back.data==expected);
	for (int y=0;y<51;++y) for (int x=0;x<101;++x)
		assert(hw.front.data[(1919-x)*1200+y]==expected[y*1920+x]);
	loseAck=true;
	scroll();
	assert(unknown && !queue.active() && queue.counts().cpuTiles==7
		&& queue.counts().backendFailures==1 && attempts==start+86);
	sample+=2000000;
	engine.CopyRect(full,1,1);
	assert(engine.stock==3 && hw.back.data==expected && opens==prior+2 && attempts==start+86);
	assert(!hw.fFloatingOverlaysLock.held && queue.close());
	unknown=false;
	puts("PASS TL13 patched DrawingEngine -> AccelerantHWInterface -> desktop queue -> render-v1"
		" -> CopyJob, READY only, alpha, clipping, overlap, fallback without replay, model");
}

// Production DrawingEngine methods and render-v1 with a simulated CopyJob.
// Compare every frame against independent clipping and a pre-scroll snapshot.
// The compositor splits damage around a stationary 13 x 11 software cursor.
void testRotatedScroll(bool& loseAck,bool& unknown,const unsigned& attempts)
{
	using namespace n150_render;
	using Clock=std::chrono::steady_clock;
	constexpr int width=1920,height=1200,w=192,h=112,frames=40;
	const Rect region[]={{0,0,w,43},{0,43,61,11},{74,43,w-74,11},{0,54,w,h-54}};
	for (unsigned rotation:{90,270}) {
		AccelerantHWInterface hw;
		hw.fRotation=rotation;
		auto& queue=hw.fDesktopQueue;
		const auto logical=desktop_view(&hw.back),front=desktop_view(&hw.front);
		Painter painter;
		DrawingEngine engine{&painter,&hw};
		auto& back=hw.back.data;
		for (int y=0;y<h;++y) for (int x=0;x<w;++x)
			back[width*y+x]=0xff000000u|uint32_t(y*257+x);
		auto expected=back,panel=hw.front.data;
		std::vector<uint32_t> snapshot(w*h);
		std::vector<int64_t> wall,publish;
		for (int n=0;n<=frames;++n) {
			const int dx=(n&1) ? 17:-13,dy=(n&2) ? 7:-9;
			const rgb_color color{uint8_t(n),0x51,0xef,0xff};
			painter.region.clip={4,2,56,28};
			for (int y=2;y<=28;++y) for (int x=4;x<=56;++x)
				expected[y*width+x]=0xff0051efu|(uint32_t(n)<<16);
			for (int y=0;y<h;++y)
				std::copy_n(expected.data()+y*width,w,snapshot.data()+y*w);
			for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
				const int sx=x-dx,sy=y-dy;
				if (sx>=0 && sx<=169 && sy>=0 && sy<=99)
					expected[y*width+x]=snapshot[sy*w+sx];
				if (x>=61 && x<74 && y>=43 && y<54) continue;
				const int at=rotation==90 ? x*height+height-1-y:(width-1-x)*height+y;
				panel[at]=expected[y*width+x];
			}

			const auto before=attempts;
			loseAck=n==frames;
			const auto start=Clock::now();
			engine.FillRect({-10,-9,73,39},color);
			const auto touched=engine.CopyRect({-3,-4,169,99},dx,dy);
			const auto drawn=Clock::now();
			DesktopQueue::Receipt out{};
			const auto result=queue.presentCompleted(logical,front,rotation,1,{1,true},region,4,out);
			const auto finish=Clock::now();
			assert(result==DesktopQueue::Transfer::Published && out.pixels==w*h-13*11);
			assert(touched.right==169+dx && touched.bottom==99+dy && !engine.stock && !painter.stock);
			assert(back==expected && hw.front.data==panel);
			if (n==frames) {
				assert(!queue.active() && unknown && !loseAck && attempts==before+2);
				assert(queue.counts().backendFailures==1 && queue.counts().cpuTiles);
				break;
			}
			assert(queue.active() && !unknown && !queue.counts().cpuTiles);
			wall.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(finish-start).count());
			publish.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(finish-drawn).count());
		}
		assert(queue.close());
		unknown=false;
		std::sort(wall.begin(),wall.end());
		std::sort(publish.begin(),publish.end());
		printf("PASS TL14 host model rotation=%u frames=40 + 1 lost ACK, clipped Fill/Copy,"
			" cursor hole and exact full buffers, draw_to_front_us p50=%lld p95=%lld"
			" front_only_us p50=%lld p95=%lld (no GPU or vblank)\n",rotation,
			(long long)wall[19]/1000,(long long)wall[37]/1000,
			(long long)publish[19]/1000,(long long)publish[37]/1000);
	}
}
