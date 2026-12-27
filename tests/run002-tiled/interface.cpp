// SPDX-License-Identifier: MIT
// Compile the component patch's method against a minimal locked buffer fixture.
#include "N150TiledRenderer.h"
#include <cassert>
#include <cstdio>
#include <vector>

using int32=int32_t;
using uint32=uint32_t;
using uint8=uint8_t;
enum { B_RGBA32, B_RGB32, B_RGB16 };
struct clipping_rect { int32 left,top,right,bottom; };
struct BRegion {
	clipping_rect rect;
	int32 CountRects() const { return 1; }
	clipping_rect RectAtInt(int32 i) const { assert(i==0); return rect; }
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
};
struct HWInterface {
	unsigned stock=0;
	void _CopyBackToFront(BRegion&) { ++stock; }
};
struct AccelerantHWInterface : HWInterface {
	struct Lock { bool IsLocked() const { return true; } } fFloatingOverlaysLock;
	unsigned fRotation=90;
	bool fFlipping=false;
	uint64_t fDesktopGeneration=1;
	n150_render::DesktopQueue fDesktopQueue;
	RenderingBuffer back{1920,1200,B_RGBA32,std::vector<uint8>(1920*1200*4,0x71)};
	RenderingBuffer front{1200,1920,B_RGB32,std::vector<uint8>(1920*1200*4,0)};
	RenderingBuffer* BackBuffer() { return &back; }
	RenderingBuffer* FrontBuffer() { return &front; }
	void _CopyBackToFront(BRegion&);
};

#include "desktop-method.inc"

int main()
{
	AccelerantHWInterface hw;
	BRegion region{{9,17,9,17}};
	const auto check=[&](size_t offset) {
		for (size_t i=0;i<hw.front.storage.size();++i)
			assert(hw.front.storage[i]==(i>=offset && i<offset+4 ? 0x71:0));
	};
	hw._CopyBackToFront(region);
	check((9*1200+1199-17)*4);
	hw.fRotation=270;
	hw._CopyBackToFront(region);
	check((9*1200+1199-17)*4);
	assert(hw.stock==0); // stale rotation cannot fall back
	++hw.fDesktopGeneration;
	hw.front.storage.assign(hw.front.storage.size(),0);
	hw._CopyBackToFront(region);
	check(((1919-9)*1200+17)*4);
	hw.fFlipping=true;
	hw._CopyBackToFront(region);
	assert(hw.stock==1);
	hw.fFlipping=false;
	hw.front.format=B_RGB16;
	hw._CopyBackToFront(region);
	assert(hw.stock==2);
	hw.front.format=B_RGB32;
	++hw.fDesktopGeneration;
	hw.front.w=1199;
	hw._CopyBackToFront(region);
	assert(hw.stock==3);
	puts("PASS TL12 patched AccelerantHWInterface method, generation, 90/270, 3 stock routes (host fixtures)");
}
