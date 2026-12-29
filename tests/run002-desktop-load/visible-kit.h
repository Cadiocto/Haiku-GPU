// SPDX-License-Identifier: MIT
// OS, window list, lock and raster storage fixtures. *.inc methods come
// from the authenticated RenkuOS and staged app_server sources.
#pragma once
#include "model.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <Region.h>
#include <GraphicsDefs.h>
#include "N150FrameClient.h"
#include "shape.inc"
#include "geometry.inc"
#include "solid.inc"

constexpr unsigned W=1920,H=1200;
#define system_time() 1
struct RenderingBuffer {
	uint32 w,h,pitch;
	int format;
	std::vector<uint32> data;
	RenderingBuffer(uint32 x,uint32 y,uint32 stride,int space=B_RGBA32)
		:w(x),h(y),pitch(stride),format(space),data(size_t(stride)*y,0x45392149) {}
	uint32 Width() const { return w; }
	uint32 Height() const { return h; }
	BRect Bounds() const { return {0,0,float(w-1),float(h-1)}; }
	uint32 BytesPerRow() const { return pitch*4; }
	size_t BitsLength() const { return data.size()*4; }
	void* Bits() { return data.data(); }
	int ColorSpace() const { return format; }
};
struct Lock {
	bool held=false,fail=false;
	bool IsLocked() const { return held; }
	bool take() { assert(!held); return held=!fail; }
	void put() { assert(held); held=false; }
};
struct BAutolock {
	Lock& lock;
	explicit BAutolock(Lock& l):lock(l) { lock.take(); }
	bool IsLocked() const { return lock.held; }
	~BAutolock() { if (lock.held) lock.put(); }
};
struct HWInterface {
	Lock fFloatingOverlaysLock,parallel;
	BRegion dirty;
	bool pending=false;
	virtual ~HWInterface()=default;
	virtual RenderingBuffer* FrontBuffer() const=0;
	virtual RenderingBuffer* BackBuffer() const=0;
	virtual bool IsDoubleBuffered() const=0;
	virtual status_t InvalidateRegion(const BRegion& damage) { dirty.Include(&damage); return B_OK; }
	RenderingBuffer* DrawingBuffer() const;
	bool HideFloatingOverlays(BRect) { return false; }
	void ShowFloatingOverlays() { abort(); }
	bool LockParallelAccess() { return parallel.take(); }
	void UnlockParallelAccess() { parallel.put(); }
	bool LockFloatingOverlays() { return fFloatingOverlaysLock.take(); }
	void UnlockFloatingOverlays() { fFloatingOverlaysLock.put(); }
	status_t PresentRegion(const BRegion& region) { return InvalidateRegion(region); }
	void SetFramePending() { pending=true; }
	#include "hw.inc"
};
struct AccelerantHWInterface:HWInterface {
	n150_render::FrameClient fFrameClient;
	n150_render::DesktopQueue fDesktopQueue;
	mutable RenderingBuffer back{W,H,W},front{H,W,H,B_RGB32};
	bool fFlipping=false;
	unsigned fRotation=90;
	uint64_t fDesktopGeneration=1;
	RenderingBuffer* FrontBuffer() const override { return &front; }
	RenderingBuffer* BackBuffer() const override { return &back; }
	bool IsDoubleBuffered() const override { return true; }
	bool TryDesktopLayers(RenderingBuffer*,const n150_render::LayerBatch&) override;
	bool TryDesktopBlt(RenderingBuffer*,const BRect&,int32,int32,const rgb_color*) override;
	bool TryDesktopBatch(RenderingBuffer*,const BRegion&,const rgb_color&,const BRegion*) override;
};
#include "accelerant.inc"
#undef system_time
struct Compositor;
struct WindowBuffer:RenderingBuffer {
	int fLeft,fTop,fWidth,fHeight,fCapacityWidth;
	uint8* fPixels;
	bool valid=true;
	WindowBuffer(int x,int y,int width,int height):RenderingBuffer(width,height,width+13),
		fLeft(x),fTop(y),fWidth(width),fHeight(height),fCapacityWidth(width+13),
		fPixels(reinterpret_cast<uint8*>(data.data())) {
		for (int j=0;j<height;++j) for (int i=0;i<width;++i)
			data[j*pitch+i]=(i+j*width+1)*0x97e379b9u;
	}
	bool HasScreenLayout() const { return false; }
	int InitCheck() const { return valid ? B_OK : B_ERROR; }
	BRect Frame() const;
	uint32 BytesPerRow() const;
	const uint8* PixelAt(int,int) const;
};
struct WindowBufferHWInterface:HWInterface {
	Compositor* fCompositor;
	mutable WindowBuffer fBuffer;
	WindowBufferHWInterface(Compositor* c,int x,int y,int w,int h)
		:fCompositor(c),fBuffer(x,y,w,h) {}
	const WindowBuffer& Buffer() const { return fBuffer; }
	RenderingBuffer* FrontBuffer() const override;
	RenderingBuffer* BackBuffer() const override;
	bool IsDoubleBuffered() const override;
	status_t InvalidateRegion(const BRegion&) override;
	void _Damaged(const BRegion&);
};
struct Window {
	Window* next=nullptr;
	WindowBufferHWInterface card;
	WindowShape shape;
	bool hidden=false,ready=true,direct=false,missing=false,underStack=false;
	uint8 alpha=255;
	BRegion transparent,updating,solid;
	Window(Compositor* c,int x,int y,int w,int h):card(c,x,y,w,h) { layout(); }
	void layout(float radius=0,bool shadow=false,bool glow=false) {
		const auto frame=card.fBuffer.Frame();
		solid.Set(frame);
		shape.SetTo({{frame,radius,radius,radius,radius}},solid,shadow,glow,make_color(17,89,250));
	}
	Window* ServerWindow() { return this; }
	WindowBufferHWInterface* BufferInterface() { return missing ? nullptr:&card; }
	Window* PreviousWindow(int32) { return next; }
	Window* TopLayerStackWindow() { return underStack ? next:this; }
	bool IsHidden() const { return hidden; }
	bool IsBufferReady() const { return ready; }
	bool IsDirectlyAccessing() const { return direct; }
	bool IsTransparent() const { return transparent.CountRects()>0; }
	const WindowShape& Shape() const { return shape; }
	uint8 CompositeAlpha() const { return alpha; }
	void GetUpdatingRegion(BRegion* region) { *region=updating; }
	const BRegion& TransparentRegion() const { return transparent; }
	const BRegion& CompositeRegion() const { return solid; }
};
struct WindowList {
	Window* top=nullptr;
	Window* LastWindow() { return top; }
};
struct Desktop {
	AccelerantHWInterface card;
	WindowList list;
	bool locked=false;
	::HWInterface* HWInterface() { return &card; }
	bool IsDirectScreenLocked() const { return locked; }
	WindowList& CurrentWindows() { return list; }
	int32 CurrentWorkspace() { return 0; }
	rgb_color CurrentBackgroundColor() { return make_color(23,37,177); }
};
// Workers run serially through the original work-stealing loop.
static unsigned wakes,failLayer;
static void release_sem_etc(int,int n,int) { wakes+=n; }
static void acquire_sem_etc(int,int,int,int) {}

struct Compositor {
	struct Wobble {
		bool isLamp=false,ready=false,flat=false;
		Window* window=nullptr;
		std::vector<uint8> snapshot;
		BRect bounds;
		BRegion area;
	};
	struct GlassWindow { BRegion glass,tinted; };
	#include "layer.inc"
	Desktop* fDesktop;
	Lock fLock,fWobbleLock,fDamageLock;
	RenderingBuffer* fBandTarget=nullptr;
	rgb_color fBandColor{};
	std::vector<Layer*> fLayers;
	std::vector<Wobble*> fWobbles;
	std::vector<uint8> fShadowColumns;
	std::vector<int> fHelpers{1,2,3};
	size_t fBandLayerCount=0;
	const BRegion* fBandBackground=nullptr;
	BRegion fCpuBackground,damage,fMoved;
	BRect fBandBounds;
	int fBandCount=0,fNextBand=0,fHelpSem=0,fHelpDoneSem=1;
	bool fBandHasGlass=false;
	int fGlassOpacity=100,fSavedPixels=0,fEdgePixels=0;
	explicit Compositor(Desktop* d):fDesktop(d) {}
	~Compositor() { for (auto* p:fLayers) delete p; }
	void Composite(const BRegion& dirty) { damage.Include(&dirty); }
	void _GetGlassDamage(const BRegion& src,BRegion& changed,BRegion& drawn,BRegion& reach) {
		changed=drawn=src; reach.MakeEmpty();
	}
	Wobble* _WobbleFor(Window*) { return nullptr; }
	const GlassWindow* _GlassFor(Window*,size_t&) { return nullptr; }
	void _DrawWobble(...) { abort(); }
	void _SavePixels(...) { abort(); }
	void _RestorePixels(...) { abort(); }
	void _MixEdges(...) { abort(); }
	void _Blur(...) { abort(); }
	void _Composite(const BRegion&,const BRegion&,BRegion*);
	void _Stock(const BRegion&,const BRegion&,BRegion*);
	bool _ComposeDesktop(BRegion&,BRegion&);
	bool _TryDesktopLayers(BRegion&);
	void _DrawBands(const BRegion&);
	void _DrawStock(const BRegion&);
	void _NextStock(std::vector<uint8>&);
	void _DrawNextBands(std::vector<uint8>&);
	void _DrawBand(const BRect&,std::vector<uint8>&);
	void _StockBand(const BRect&,std::vector<uint8>&);
	void _Copy(RenderingBuffer*,Window*,const BRegion&);
	void _Fill(RenderingBuffer*,const BRegion&,const rgb_color&);
	void _Blend(RenderingBuffer*,Window*,const BRegion&,uint8);
	void _BlendEdges(RenderingBuffer*,Window*,const BRegion&,uint8);
	void _BlendPixels(RenderingBuffer*,Window*,const BRegion&,uint8);
	void _DrawShadow(RenderingBuffer*,Window*,const BRegion&,std::vector<uint8>&);
};
#include "window.inc"
#include "composition.inc"
#include "stock.inc"

struct SimpleTransform {
	BPoint fOffset{0,0};
	float fScale=1;
	#include "simple.inc"
};
struct DrawState {
	bool masked=false,subpixel=false;
	BPoint fCombinedOrigin{0,0};
	float fCombinedScale=1;
	const void* GetAlphaMask() const { return masked ? this:nullptr; }
	bool SubPixelPrecise() const { return subpixel; }
	void Transform(SimpleTransform&) const;
};
struct Canvas {
	DrawState* fDrawState=nullptr;
	virtual ~Canvas()=default;
	SimpleTransform PenToScreenTransform() const;
	virtual void _LocalToScreenTransform(SimpleTransform&) const=0;
};
struct View:Canvas {
	BRect fFrame;
	BPoint fScrollingOffset{0,0};
	View* fParent=nullptr;
	void _LocalToScreenTransform(SimpleTransform&) const override;
};
#ifndef GCC_2_NRV
#define GCC_2_NRV(x)
#endif
#include "server.inc"
union pixel32 { uint8 data8[4]; uint32 data32; };
static void gfxset32(uint8* dst,uint32 color,size_t bytes) {
	std::fill_n(reinterpret_cast<uint32*>(dst),bytes/4,color);
}
struct Painter {
	struct Buffer {
		RenderingBuffer* target;
		uint8* row_ptr(int index) const { assert(!index); return static_cast<uint8*>(target->Bits()); }
		uint32 stride() const { return target->BytesPerRow(); }
	};
	struct Renderer {
		BRegion* clip;
		int offsetX,offsetY,i;
		void first_clip_box() { i=0; }
		bool next_clip_box() { return ++i<clip->CountRects(); }
		int xmin() { return clip->RectAtInt(i).left; }
		int xmax() { return clip->RectAtInt(i).right; }
		int ymin() { return clip->RectAtInt(i).top; }
		int ymax() { return clip->RectAtInt(i).bottom; }
		void translate_to_base_ren(int& x,int& y) { x-=offsetX; y-=offsetY; }
	};
	Buffer fBuffer;
	mutable Renderer fBaseRenderer;
	BRegion* fClippingRegion;
	bool fValidClipping=true,fSubpixelPrecise=false,identity=true;
	int mode=B_OP_COPY;
	unsigned stock=0;
	alignas(8) pattern pat=B_SOLID_HIGH;
	rgb_color high=make_color(0x55,0x81,0xa7);
	Painter(RenderingBuffer* target,BRegion& region,int x=0,int y=0)
		:fBuffer{target},fBaseRenderer{&region,x,y,0},fClippingRegion(&region) {}
	const BRegion* ClippingRegion() const { return fClippingRegion; }
	BRect Bounds() const { return BRect(0,0,W-1,H-1); }
	bool IsIdentityTransform() const { return identity; }
	const pattern& Pattern() const { return pat; }
	int DrawingMode() const { return mode; }
	rgb_color HighColor() const { return high; }
	void SetDrawState(const DrawState* state,int,int) { fSubpixelPrecise=state->subpixel; }
	BRect _Clipped(const BRect&) const;
	BRect AlignRect(BRect) const;
	BRect TransformAndClipRect(BRect r) const { return _Clipped(r); }
	void FillRect(const BRect&,const rgb_color&) const;
	void FillRect(BRect r) { ++stock; FillRect(r,high); }
};
#include "painter.inc"
struct DrawingEngine {
	Painter* fPainter;
	HWInterface* fGraphicsCard;
	bool fDesktopOpaqueState=false,fHasRendererOffset=false,fCopyToFront=true;
	void SetDrawState(const DrawState*,int32,int32);
	void FillRect(BRect);
	void FillRegion(BRegion&);
	bool GetSingleClippedFillRect(const BRect&,const BRect&,BRect&) const;
};
#define ASSERT_PARALLEL_LOCKED() ((void)0)
#include "drawing-methods.inc"
#undef ASSERT_PARALLEL_LOCKED
enum { AS_FILL_RECT=1,AS_FILL_REGION=2 };
struct Link {
	BRect rect;
	BRegion region;
	int code=0;
	void StartMessage(int what) { code=what; }
	template<typename T> void Attach(T r) { rect=r; }
	void AttachRegion(const BRegion& r) { region=r; }
	template<typename T> status_t Read(T* r) { *r=rect; return B_OK; }
	status_t ReadRegion(BRegion* r) { *r=region; return B_OK; }
};
struct Owner { Link* fLink; };
struct BView {
	Owner* fOwner;
	View* fCurrentView;
	DrawingEngine* drawingEngine;
	void _CheckLockAndSwitchCurrent() {}
	void _UpdatePattern(pattern pat) { drawingEngine->fPainter->pat=pat; }
	void _FlushIfNotInTransaction() {
		Link& link=*fOwner->fLink;
		switch (link.code) {
#define DTRACE(x) ((void)0)
			#include "dispatch.inc"
#undef DTRACE
			default: abort();
		}
	}
	void FillRect(BRect,pattern=B_SOLID_HIGH);
	void FillRegion(BRegion*,pattern=B_SOLID_HIGH);
};
#include "bview.inc"
