// SPDX-License-Identifier: MIT
// Staged window, compositor, screen methods and the real frame client.
// Modelled locks, display and engine. Never accesses a device.
#include "model.h"
#include "N150FrameClient.h"
#include "N150DesktopRun.h"
#include <algorithm>
#include <cassert>
#include <vector>
#include <climits>
#include <cstdarg>
using namespace n150_render;
using namespace n150_run;
using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
using int64=int64_t;
constexpr int B_OK=0,B_RGBA32=1,B_RGB32=2;
struct rgb_color { uint8 red,green,blue,alpha; };
struct BRect { float left,top,right,bottom; };
struct clipping_rect { int32 left,top,right,bottom; };
struct BRegion {
	std::vector<clipping_rect> rects;
	int32 CountRects() const { return rects.size(); }
	clipping_rect RectAtInt(int j) const { return rects.at(j); }
};
struct Lock {
	bool busy=false,held=false;
	int LockWithTimeout(int n) { assert(!held && !n); if (busy) return -1; held=true; return 0; }
	void Unlock() { assert(held); held=false; }
};
struct RenderingBuffer {
	Surface view;
	int ColorSpace() const { return B_RGBA32; }
};
struct WindowBuffer : RenderingBuffer {
	BRect frame;
	bool direct=false;
	bool HasScreenLayout() const { return direct; }
	int InitCheck() const { return view.pixels ? B_OK:-1; }
	BRect Frame() const { return frame; }
	uint32 BytesPerRow() const { return view.pitch; }
	const uint8* PixelAt(int32 x,int32 y) const {
		assert(x==frame.left && y==frame.top);
		return view.pixels;
	}
};
Surface desktop_view(RenderingBuffer* buffer) { return buffer->view; }
int64 system_time() { return 1000000+model.sequence; }
struct HWInterface {
	Lock access;
	bool LockParallelAccess() { return !access.LockWithTimeout(0); }
	void UnlockParallelAccess() { access.Unlock(); }
	virtual bool TryWindowBatch(const WindowBatch&)=0;
};
struct AccelerantHWInterface : HWInterface {
	RenderingBuffer modelBack{},modelFront{};
	RenderingBuffer* BackBuffer() { assert(fFloatingOverlaysLock.held);return &modelBack; }
	RenderingBuffer* FrontBuffer() { assert(fFloatingOverlaysLock.held);return &modelFront; }
	uint64_t fDesktopGeneration=1,fVerifiedDesktop=1,fPendingDesktop=0,fRotation=90;
	bool fFlipping=false;
	FrameClient fFrameClient;
	DesktopQueue fDesktopQueue;
	Lock fFloatingOverlaysLock;
	bool TryWindowBatch(const WindowBatch&) override;
};
struct Desktop {
	AccelerantHWInterface card;
	bool direct=false;
	::HWInterface* HWInterface() { return &card; }
	bool IsDirectScreenLocked() { return direct; }
};
struct Compositor {
	Desktop* fDesktop;
	Lock fLock;
	bool TryWindowBatch(const WindowBatch&);
};
struct WindowBufferHWInterface {
	WindowBuffer fBuffer{};
	struct Window {
		Window* ServerWindow() { return this; }
		int32 ClientTeam() const { return 73; }
	} testWindow;
	Window* fWindow=&testWindow;
	uint32 fWindowSamples=0;
	Compositor* fCompositor=nullptr;
	bool TryDesktopBlt(RenderingBuffer*,const BRect&,int32,int32,const rgb_color*);
	bool TryDesktopBatch(RenderingBuffer*,const BRegion&,const rgb_color&,const BRegion*);
	bool TryDesktopMove(RenderingBuffer*,const BRegion&,int32,int32,bool&);
	bool _TryWindow(const BRect*,const BRegion*,const BRegion*,int32,int32,const rgb_color*,bool* = nullptr);
};
static unsigned streamLosses=0;
static unsigned routes=0,accepted=0,declined=0;
static FILE* trace=nullptr;
static inline void debug_printf(const char* line,...)
{
	if (!strcmp(line,"app_server TL18 compose_cpu stream_lost=1\n")) {
		++streamLosses;
		return;
	}
	char row[384]{};
	va_list args;
	va_start(args,line);
	int n=vsnprintf(row,sizeof(row),line,args);
	va_end(args);
	assert(n>0 && size_t(n)<sizeof(row));
	unsigned team,sample,px,done,deferred,cpu;
	unsigned long long start,end,gen,client,complete;
	char kind[10];
	assert(sscanf(row,"app_server TL18 frame_window_route team=%u sample=%u start_us=%llu "
		"end_us=%llu kind=%9s pixels=%u gen=%llu client=%llu complete=%llu verified=%u deferred=%u cpu=%u",
		&team,&sample,&start,&end,kind,&px,&gen,&client,&complete,&done,&deferred,&cpu)==12);
	assert(team==73 && sample && (sample<=32 || !(sample%120)) && start<=end && px>=4096);
	assert(done+cpu==1 && deferred<=cpu && end==1000000+model.sequence);
	if (done || deferred)
		assert(gen==7 && client==3 && complete==model.sequence);
	if (trace) assert(fputs(row,trace)>=0);
	++routes;
	accepted+=done;
	declined+=deferred;
}
#include "window-methods.inc"

// Count whole scratch clears during real -O2 submissions, outside the
// eight independent mask audits (the audit allocates its own images).
uintptr_t windowScratch=0;
bool windowDeferred=false;
static unsigned fullClears;
extern "C" void* __real_memset(void*,int,size_t);
extern "C" void* __wrap_memset(void* p,int c,size_t n)
{
	if (!c && n==N150_FRAME_BYTES
		&& (uintptr_t(p)==windowScratch || uintptr_t(p)==windowScratch+N150_FRAME_BYTES))
		++fullClears;
	return __real_memset(p,c,n);
}

static void run(unsigned rotation, bool lose)
{
	model={};
	streamLosses=routes=accepted=declined=0;
	Scene scene(true);
	constexpr unsigned W=1920,H=1200,pitch=997;
	std::vector<uint32> front(W*H,17),back(W*H,73);
	std::vector<uint32> bitmap(pitch*scene.h+32,97),expected(scene.w*scene.h);
	scene.seed(expected.data());
	for (unsigned y=0;y<scene.h;++y)
		memcpy(bitmap.data()+16+y*pitch,expected.data()+y*scene.w,4*scene.w);
	Desktop desktop;
	Compositor compositor{&desktop,{}};
	auto& card=desktop.card;
	card.fRotation=rotation;
	card.modelFront.view={reinterpret_cast<uint8*>(front.data()),W*H*4,H,W,H*4};
	card.modelBack.view={reinterpret_cast<uint8*>(back.data()),W*H*4,W,H,W*4};
	WindowBufferHWInterface w;
	w.fCompositor=&compositor;
	auto& b=w.fBuffer;
	b.frame={0,0,959,639};
	b.view={reinterpret_cast<uint8*>(bitmap.data()+16),pitch*scene.h*4,scene.w,scene.h,pitch*4};
	const rgb_color red{255,0,0,255},alpha{255,0,0,128};
	const BRect part{0,0,99,99};
	const auto test=[&](){return w.TryDesktopBlt(&b,part,0,0,&red);};
	const auto unlocked=[&]() {
		assert(!card.access.held && !card.fFloatingOverlaysLock.held && !compositor.fLock.held);
	};
	for (bool* blocked:{&b.direct,&desktop.direct,&card.fFlipping,&card.access.busy,
		&compositor.fLock.busy,&card.fFloatingOverlaysLock.busy}) {
		*blocked=true;
		assert(!test());
		*blocked=false;
		unlocked();
	}
	card.fPendingDesktop=1;
	assert(!test());
	card.fPendingDesktop=0;
	card.fVerifiedDesktop=2;
	assert(!test());
	card.fVerifiedDesktop=1;
	card.fRotation=0;
	assert(!test());
	card.fRotation=rotation;
	assert(!w.TryDesktopBlt(&b,part,0,0,&alpha));
	for (int x:{-1,INT_MIN,INT_MAX,861}) assert(!w.TryDesktopBlt(&b,part,x,0,nullptr));
	assert(!w.TryDesktopBlt(&b,{0.25,0,70,100},0,0,&red));
	assert(!w.TryDesktopBlt(&b,{0,0,7,9},0,0,&red));
	assert(!w.TryDesktopBlt(&b,{0,0,970,100},0,0,&red));
	assert(!w.TryDesktopBlt(&card.modelBack,part,0,0,&red));
	BRegion invalid{{{0,0,120,120},{0,0,20,20}}};
	assert(!w.TryDesktopBatch(&b,invalid,red,nullptr));
	const auto saved=b.view;
	b.view.pixels=card.modelBack.view.pixels;
	assert(!test());
	b.view=saved;
	b.view.pitch=36;
	assert(!test());
	b.view=saved;
	assert(!model.sequence && routes && !accepted && !declined);
	routes=w.fWindowSamples=0;
	const auto& t=card.fFrameClient.traffic();
	uint64_t total=0;
	const unsigned n=lose ? 8:480;
	for (unsigned i=0;i<n;++i) {
		if (i==8) {
			assert(windowScratch);
			fullClears=0;
		}
		model.audit=i<8;
		const auto op=scene.step(i);
		const int32 y0=50+3*(i%320<=160 ? i%320:320-i%320);
		const int32 x0=i%4==0 ? 123:0;
		b.frame={float(x0),float(y0),float(x0+959),float(y0+639)};
		const auto a=op.dst[0];
		const rgb_color color{uint8(op.color>>16),uint8(op.color>>8),uint8(op.color),255};
		const bool copy=op.kind==Step::Copy;
		if (op.kind==Step::Batch) {
			BRegion requested;
			for (auto r:op.dst)
				requested.rects.push_back({x0+int(r.x),y0+int(r.y),x0+int(r.x+r.w-1),y0+int(r.y+r.h-1)});
			BRegion clip{{{x0,y0,x0+959,y0+639}}};
			assert(w.TryDesktopBatch(&b,requested,color,&clip));
		} else {
			const auto x=x0+(copy ? op.x:a.x),y=y0+(copy ? op.y:a.y);
			const BRect r{float(x),float(y),float(x+a.w-1),float(y+a.h-1)};
			assert(w.TryDesktopBlt(&b,r,x0+int(a.x)-int(x),y0+int(a.y)-int(y),copy ? nullptr:&color));
		}
		scene.cpu(expected.data(),op);
		total+=op.pixels();
		for (unsigned y=0;y<scene.h;++y) {
			const auto* row=bitmap.data()+16+pitch*y;
			assert(!memcmp(row,expected.data()+scene.w*y,4*scene.w));
			for (unsigned x=scene.w;x<pitch;++x) assert(row[x]==97);
		}
		unlocked();
	}
	assert(routes==accepted && routes==(lose ? 8:36) && !declined);
	if (n>8) {
		printf("WINDOW steady_ops=%u full_clears=%u GPU=NOT_RUN\n",n-8,fullClears);
		fflush(stdout);
		assert(fullClears==0);
	}
	assert(t.windowPixels==total && t.windowBatches==n/4 && t.windowFills==n/4
		&& t.windowCopies==n/2 && t.completed==n && t.verified==n && !t.layerFrames);
	for (unsigned k=0;k<16;++k) assert(bitmap[k]==97 && bitmap[bitmap.size()-1-k]==97);
	// A partial clip with two independent spans. No write outside either.
	b.frame={0,0,959,639};
	BRegion all{{{0,0,959,639}}},clips{{{5,17,60,112},{201,300,450,500}}};
	const auto old=bitmap;
	model.audit=false;
	model.drop=lose;
	assert(w.TryDesktopBatch(&b,all,red,&clips)==!lose);
	for (unsigned y=0;y<scene.h;++y) for (unsigned x=0;x<scene.w;++x) {
		const bool inside=(x>=5 && x<=60 && y>=17 && y<=112) || (x>=201 && x<=450 && y>=300 && y<=500);
		const auto k=16+pitch*y+x;
		assert(bitmap[k]==(!lose && inside ? 0xffff0000u:old[k]));
	}
	assert(t.windowBatches==n/4+!lose && t.failed==lose);
	// A lost WindowBuffer reply must stop the binding *before* any later
	// layer draw. Refused geometry and busy locks must never trip it.
	assert(streamLosses==unsigned(lose));
	assert(card.fVerifiedDesktop==(lose ? UINT64_MAX:card.fDesktopGeneration));
	if (lose) {
		const auto attempted=t.attempted;
		assert(!test() && t.completed==n && t.windowPixels==total);
		assert(streamLosses==1 && t.attempted==attempted);
	}
	if (!lose) {
		// Drag a decorated frame over each pair of edges. Only visible
		// blits are eligible, even if the buffer extends off screen.
		model.audit=true;
		for (bool negative:{true,false}) {
			const int ox=negative ? -35:1198,oy=negative ? -28:568;
			b.frame={float(ox),float(oy),float(ox+959),float(oy+639)};
			const int left=negative ? 1:1200,top=negative ? 1:600;
			const BRect source{float(left),float(top),float(left+99),float(top+99)};
			const auto before=model.sequence;
			assert(!w.TryDesktopBlt(&b,source,negative ? -2:621,0,nullptr));
			assert(!w.TryDesktopBlt(&b,source,0,negative ? -2:501,nullptr));
			const BRect hidden=negative ? BRect{-1,-1,88,88}:BRect{1841,1120,1920,1200};
			assert(!w.TryDesktopBlt(&b,hidden,0,0,&red));
			assert(model.sequence==before);
			const auto original=bitmap;
			auto after=original;
			for (unsigned y=0;y<100;++y) {
				const auto k=16+pitch*(top-oy+y)+(left-ox);
				memcpy(after.data()+k+pitch+1,original.data()+k,400);
			}
			assert(w.TryDesktopBlt(&b,source,1,1,nullptr));
			assert(model.sequence==before+1 && bitmap==after);
			unlocked();
		}
		// With no horizontal overlap, guard the entire source, not
		// the unowned gap between the two rectangles.
		b.frame={0,0,959,639};
		for (int dx:{500,-500}) {
			const int x=dx>0 ? 0:500;
			const auto original=bitmap;
			auto after=original;
			for (unsigned y=0;y<100;++y) {
				const auto k=16+pitch*y+x;
				memcpy(after.data()+k+dx,original.data()+k,400);
			}
			assert(w.TryDesktopBlt(&b,{float(x),0,float(x+99),99},dx,0,nullptr));
			assert(bitmap==after);
		}
		// Alternate shifted copies, fills and fragmented moves while a
		// peer owns the engine. A refusal must neither advance sequence
		// nor erase CPU changes, even when the next operation differs.
		const auto ready=model.sequence;
		const auto transfers=model.transfers;
		const auto unavailable=t.unavailable;
		const auto verified=t.verified;
		const auto committed=t.committed;
		fullClears=0;
		routes=accepted=w.fWindowSamples=0;
		windowDeferred=true;
		for (unsigned j=0;j<4;++j) {
			bitmap[16]=0x1234abcd+j;
			const auto snapshot=bitmap;
			assert(!w.TryDesktopBlt(&b,{0,0,958,638},1,1,nullptr));
			assert(!test());
			bool cpuMove=false;
			assert(!w.TryDesktopMove(&b,clips,1,1,cpuMove) && cpuMove);
			assert(!w.TryDesktopBatch(&b,all,red,&clips));
			assert(bitmap==snapshot);
			unlocked();
		}
		windowDeferred=false;
		assert(declined==16 && routes==16 && !accepted);
		printf("WINDOW angle=%u deferred=16 full_clears=%u GPU=NOT_RUN\n",
			rotation,fullClears);
		fflush(stdout);
		assert(fullClears==0 && model.sequence==ready && model.transfers==transfers);
		assert(!streamLosses && model.opens==1 && t.unavailable==unavailable+16);
		assert(t.deferred==16 && t.deferredSparse==16 && t.deferredMaxUs<=t.deferredUs);
		assert(t.deferredPixels==4*(959*639+100*100+2*(56*96+250*201)));
		assert(!t.failed && t.verified==verified && t.committed==committed);
		assert(t.completed==ready && t.submitted==ready && t.issued==ready);
		bitmap[16]=0xff24780e;
		assert(w.TryDesktopBlt(&b,part,1,1,nullptr));
		assert(bitmap[16+pitch+1]==0xff24780e && model.sequence==ready+1);
		assert(routes==17 && accepted==1 && declined==16);
		const auto before=model.sequence;
		for (BRect bad:{BRect{-0.5,0,958,639},BRect{-40,0,1880,639},
			BRect{0,-29,959,1171},BRect{-1e30f,0,959,639},BRect{0,0,959,1e30f}}) {
			b.frame=bad;
			assert(!test());
		}
		assert(model.sequence==before);
		// Corrupt the first exposed source byte, outside the shifted
		// destination. A rejected frame must not touch the live window.
		b.frame={0,0,959,639};
		const auto original=bitmap;
		model.gap=true;
		model.gapFromEnd=N150_FRAME_BYTES-1;
		assert(!w.TryDesktopBlt(&b,{0,0,958,638},1,1,nullptr));
		assert(bitmap==original && streamLosses==1 && t.failed==1 && t.completed==before);
		unlocked();
	}
	assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
	assert(std::all_of(back.begin(),back.end(),[](auto p){return p==73;}));
	unlocked();
	printf("WINDOW angle=%u sequence=%u copy=%u fill=%u batch=%u pixels=%llu drop=%u GPU=NOT_RUN\n",
		rotation,n,n/2,n/4,n/4,(unsigned long long)total,unsigned(lose));
}
#include "window-projection.inc"

int main(int argc,char** argv)
{
	for (auto angle:{90u,270u}) { projections(angle); splitScroll(angle); }
	for (auto angle:{90u,270u}) for (bool lose:{true,false}) {
		if (argc==2 && angle==90 && !lose) {
			trace=fopen(argv[1],"w");
			assert(trace);
		}
		run(angle,lose);
		if (trace) assert(!fclose(trace));
		trace=nullptr;
	}
	puts("PASS staged WindowBuffer to wrapped BCS, guarded pitches, partial fills, stale orientation, lost return");
}
