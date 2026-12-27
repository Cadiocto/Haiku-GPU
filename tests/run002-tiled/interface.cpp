// SPDX-License-Identifier: MIT
// Test patched HWInterface + AccelerantHWInterface with instrumented cursor,
// region and stock copy fixtures. No target code or hardware runs.
#include "N150TiledRenderer.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
using status_t=int;
enum { B_RGBA32, B_RGB32, B_RGB16 };
enum {B_OK=0, B_BUSY=-1, B_BAD_VALUE=-2, B_NO_INIT=-3};
struct IntRect {
	int32 left,top,right,bottom;
	bool IsValid() const { return left<=right && top<=bottom; }
	IntRect operator&(IntRect b) const {
		return {std::max(left,b.left),std::max(top,b.top),
			std::min(right,b.right),std::min(bottom,b.bottom)};
	}
	bool Intersects(IntRect b) const { return (*this&b).IsValid(); }
};
using BRect=IntRect;
using clipping_rect=IntRect;
struct BRegion {
	std::vector<IntRect> parts;
	BRegion()=default;
	void Include(IntRect r) { if (r.IsValid()) parts.push_back(r); }
	void Include(BRegion* b) { for (auto r:b->parts) Include(r); }
	explicit BRegion(BRect area) : parts{area} {}
	void Exclude(IntRect c) {
		const auto a=parts[0],x=a&c;
		if (!x.IsValid()) return;
		parts.clear();
		auto add=[&](IntRect r){ if (r.IsValid()) parts.push_back(r); };
		add({a.left,a.top,a.right,x.top-1});
		add({a.left,x.top,x.left-1,x.bottom});
		add({x.right+1,x.top,a.right,x.bottom});
		add({a.left,x.bottom+1,a.right,a.bottom});
	}
	int32 CountRects() const { return parts.size(); }
	clipping_rect RectAtInt(int32 i) const { return parts.at(i); }
};
struct RenderingBuffer {
	uint32 w,h;
	int format;
	std::vector<uint8> storage;
	uint32 Width() const { return w; }
	uint32 Height() const { return h; }
	uint32 BytesPerRow() const { return w*4; }
	uint32 BitsLength() const { return storage.size(); }
	void* Bits() { return storage.data(); }
	int ColorSpace() const { return format; }
	IntRect Bounds() const { return {0,0,int32(w)-1,int32(h)-1}; }
};
struct HWInterface {
	struct LockGuard {
		bool held=false,fail=false;
		bool IsLocked() const { return held; }
		bool Lock() { assert(!held); return held=!fail; }
		void Unlock() { assert(held); held=false; }
	} fFloatingOverlaysLock;
	unsigned stock=0;
	mutable unsigned cursorReads=0;
	bool fFramePending=false,fHardwareCursorEnabled=false;
	mutable BRegion fPendingCursorDamage;
	RenderingBuffer back{1920,1200,B_RGBA32,std::vector<uint8>(1920*1200*4,0x71)};
	RenderingBuffer front{1200,1920,B_RGB32,std::vector<uint8>(1920*1200*4,0)};
	IntRect cursor{22,25,30,31};
	IntRect _CursorFrame() const { return cursor; }
	RenderingBuffer* BackBuffer() const { return const_cast<RenderingBuffer*>(&back); }
	RenderingBuffer* FrontBuffer() const { return const_cast<RenderingBuffer*>(&front); }
	bool IsDoubleBuffered() const { return true; }
	virtual void _DrawCursor(IntRect area) const { if (area.Intersects(cursor)) ++cursorReads; }
	status_t CopyBackToFront(const BRect&);
	virtual status_t _CopyBackToFront(BRegion&) { ++stock; return B_OK; }
};
struct AccelerantHWInterface : HWInterface {
	unsigned fRotation=90;
	bool fFlipping=false;
	uint64_t fDesktopGeneration=1;
	n150_render::DesktopQueue fDesktopQueue;
	LockGuard fFlipLock;
	BRegion lastFrame;
	status_t invalidated=B_OK;
	void _TakeCursorDamage(BRegion& frame) {
		assert(fFlipLock.held && fFloatingOverlaysLock.held);
		frame.Include(&fPendingCursorDamage);
		fPendingCursorDamage.parts.clear();
		fFramePending=false;
	}
	status_t InvalidateRegion(const BRegion& frame) {
		lastFrame=frame;
		return invalidated;
	}
	status_t PresentRegion(const BRegion&);
	status_t _CopyBackToFront(BRegion&) override;
	void _DrawCursor(IntRect) const override;
};
struct BAutolock {
	HWInterface::LockGuard& lock;
	explicit BAutolock(HWInterface::LockGuard& l):lock(l) { lock.Lock(); }
	bool IsLocked() const { return lock.IsLocked(); }
	~BAutolock() { if (IsLocked()) lock.Unlock(); }
};
#include "desktop-method.inc"

int main()
{
	AccelerantHWInterface hw;
	const IntRect area{10,10,50,45};
	auto& lock=hw.fFloatingOverlaysLock;
	const auto directCursor=[&] {
		assert(lock.Lock());
		hw._DrawCursor(hw.cursor);
		lock.Unlock();
	};
	for (unsigned angle:{90,270}) {
		hw.fRotation=angle;
		++hw.fDesktopGeneration;
		std::fill(hw.front.storage.begin(),hw.front.storage.end(),0);
		const auto reads=hw.cursorReads;
		assert(hw.CopyBackToFront(area)==B_OK && !lock.held && hw.cursorReads==reads+1);
		// The separate cursor fixture counts redraws without changing pixels.
		for (int y=0;y<1200;++y) for (int x=0;x<1920;++x) {
			const auto dst=angle==90 ? x*1200+1199-y:(1919-x)*1200+y;
			const IntRect point{x,y,x,y};
			const bool dirty=area.Intersects(point) && !hw.cursor.Intersects(point);
			for (int c=0;c<4;++c) assert(hw.front.storage[dst*4+c]==(dirty?0x71:0));
		}
		assert(hw.CopyBackToFront(hw.cursor)==B_OK && hw.cursorReads==reads+2);
		directCursor();
		assert(hw.cursorReads==reads+3 && !hw.stock);
		const auto prior=hw.front.storage;
		hw.fFramePending=true;
		hw.fPendingCursorDamage.parts.clear();
		assert(hw.CopyBackToFront(area)==B_BUSY && hw.fPendingCursorDamage.CountRects()==5);
		directCursor();
		assert(hw.fPendingCursorDamage.CountRects()==6);
		hw.fFramePending=false;
		hw.fRotation=360-angle;
		assert(hw.CopyBackToFront(area)==B_BUSY && hw.CopyBackToFront(hw.cursor)==B_BUSY);
		directCursor();
		hw.fRotation=angle;
		lock.fail=true;
		assert(hw.CopyBackToFront(area)==B_BUSY && !lock.held);
		lock.fail=false;
		hw.front.w=1199;
		assert(hw.CopyBackToFront(area)==B_BUSY && hw.CopyBackToFront(hw.cursor)==B_BUSY);
		directCursor();
		hw.front.w=1200;
		hw.front.format=B_RGB16;
		assert(hw.CopyBackToFront(area)==B_BAD_VALUE);
		directCursor();
		hw.front.format=B_RGB32;
		assert(hw.cursorReads==reads+3 && hw.front.storage==prior && !hw.stock && !lock.held);
	}
	hw.fFlipping=true;
	assert(hw.CopyBackToFront(area)==B_OK && hw.stock==1);
	hw.fFlipping=false;
	hw.fRotation=180;
	assert(hw.CopyBackToFront(area)==B_OK && hw.stock==2);
	hw.fRotation=270;
	++hw.fDesktopGeneration;
	hw.front.w=1199;
	hw.back.h=1199;
	assert(hw.CopyBackToFront(area)==B_OK && hw.stock==3);
	const auto reads=hw.cursorReads;
	hw.fDesktopGeneration=UINT64_MAX;
	assert(hw.CopyBackToFront(area)==B_BUSY);
	directCursor();
	assert(hw.cursorReads==reads && hw.stock==3 && !lock.held);
	hw.fPendingCursorDamage.parts.clear();
	hw.fPendingCursorDamage.Include(hw.cursor);
	hw.fFramePending=true;
	hw.fFlipLock.fail=true;
	assert(hw.PresentRegion(BRegion(area))==B_BUSY && hw.fFramePending && !lock.held);
	hw.fFlipLock.fail=false;
	hw.invalidated=B_BUSY;
	assert(hw.PresentRegion(BRegion(area))==B_BUSY && !hw.fFramePending);
	assert(hw.fPendingCursorDamage.CountRects()==2 && !lock.held);
	hw.invalidated=B_OK;
	assert(hw.PresentRegion(BRegion())==B_OK && !hw.fPendingCursorDamage.CountRects());
	assert(hw.lastFrame.CountRects()==2 && hw.lastFrame.parts[0].left==area.left
		&& hw.lastFrame.parts[1].left==hw.cursor.left);
	puts("PASS TL13 failed rotated present preserves frame and cursor damage for retry");
	puts("PASS TL12 patched caller and consumer, 90/270 cursor hole, pending damage,"
		" stale/empty/direct cursor held, mismatched layout, lock failure, 3 stock routes (host)");
}
