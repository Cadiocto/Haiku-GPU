// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include "Run002FrameClock.h"
#include "Run002StageTile.h"

#include <algorithm>
#include <new>

namespace n150_render {
namespace {
constexpr uint32_t kWidth=1920,kHeight=1200,kCols=256,kRows=16;
static_assert(kWidth%64==0,"whole logical row");

bool validPair(Surface src,Surface dst)
{
	if (!src.valid() || !dst.valid()) return false;
	const uintptr_t a=uintptr_t(src.pixels),b=uintptr_t(dst.pixels);
	return a>=b+size_t(dst.pitch)*(dst.height-1)+size_t(dst.width)*4
		|| b>=a+size_t(src.pitch)*(src.height-1)+size_t(src.width)*4;
}

bool supported(Surface src,Surface dst,unsigned rotation)
{
	return (rotation==90 || rotation==270) && src.width==kWidth && src.height==kHeight
		&& dst.width==kHeight && dst.height==kWidth && dst.pitch==4800;
}
}

// Exact union in logical coordinates. A bounding box would overwrite clean
// pixels in the holes between windows. The bitset and tile are heap-resident,
// fixed at 288000 bytes and 16384 bytes regardless of rectangle count.
struct ScreenDamage::Data {
	uint64_t dirty[kHeight][kWidth/64]{};
	uint32_t tile[kRows*kCols];
	uint32_t left=kWidth,top=kHeight,right=0,bottom=0;

	// Identity only. No caller buffer is retained or dereferenced between
	// frames. A changed binding needs explicit damage for the whole panel.
	uintptr_t source=0,front=0;
	uint32_t pitch=0;
	unsigned angle=0;
	bool full() const {
		if (left || top || right!=kWidth || bottom!=kHeight) return false;
		for (const auto& row:dirty)
			for (auto word:row) if (word!=UINT64_MAX) return false;
		return true;
	}
	// Find the next set (or clear) bit, including runs straddling a word.
	// Each row is an integral number of 64-bit words. Never scan past right.
	uint32_t nextBit(uint32_t x,uint32_t y,bool set) const {
		while (x<right) {
			const auto word=dirty[y][x/64];
			const auto bits=(set ? word:~word)&(UINT64_MAX<<(x%64));
			if (bits) return std::min(right,(x/64)*64+uint32_t(__builtin_ctzll(bits)));
			x=(x/64+1)*64;
		}
		return right;
	}
	// A single-word mask, valid even for the full [0,64) interval.
	static uint64_t mask(uint32_t x,uint32_t end) {
		return (UINT64_MAX<<(x%64)) & (UINT64_MAX>>(63-((end-1)%64)));
	}
	void range(uint32_t y,uint32_t x,uint32_t stop,bool add) {
		while (x<stop) {
			const auto end=std::min(stop,(x/64+1)*64);
			auto& word=dirty[y][x/64];
			if (add) word|=mask(x,end);
			else word&=~mask(x,end);
			x=end;
		}
	}
	bool contains(uint32_t y,uint32_t x,uint32_t stop) const {
		while (x<stop) {
			const auto end=std::min(stop,(x/64+1)*64);
			if (~dirty[y][x/64]&mask(x,end)) return false;
			x=end;
		}
		return true;
	}
	void rotate(Surface src,Surface dst,bool clockwise,uint32_t x0,uint32_t y0,
		uint32_t x1,uint32_t y1) {
		// 90: (x,y) -> (1199-y,x). 270: (x,y) -> (y,1919-x).
		const uint32_t dx=clockwise ? kHeight-y1:y0,dy=clockwise ? x0:kWidth-x1;
		const ptrdiff_t colStep=clockwise ? -ptrdiff_t(src.pitch):ptrdiff_t(src.pitch);
		const ptrdiff_t rowStep=clockwise ? 4:-4;
		const auto* origin=src.pixels+size_t(clockwise ? y1-1:y0)*src.pitch
			+size_t(clockwise ? x0:x1-1)*4;
		bool streamed=false;
		for (uint32_t r=0;r<x1-x0;r+=kRows) {
			const uint32_t rows=std::min(kRows,x1-x0-r);
			for (uint32_t c=0;c<y1-y0;c+=kCols) {
				const uint32_t cols=std::min(kCols,y1-y0-c);
				Run002StageQuarterTurn(origin+ptrdiff_t(c)*colStep+ptrdiff_t(r)*rowStep,
					colStep,rowStep,cols,rows,tile,kCols);
				for (uint32_t i=0;i<rows;++i)
					streamed|=Run002StoreFrontRow(dst.pixels+size_t(dy+r+i)*dst.pitch+(dx+c)*4,
						tile+i*kCols,cols);
			}
		}
		Run002FinishFrontTile(streamed);
	}
};

ScreenDamage::ScreenDamage() : fData(new(std::nothrow) Data) {}
ScreenDamage::~ScreenDamage() { delete fData; }

bool ScreenDamage::add(Rect r)
{
	if (!fData) return false;
	const int64_t x0=std::max<int64_t>(0,r.x),y0=std::max<int64_t>(0,r.y);
	const int64_t x1=std::min<int64_t>(kWidth,int64_t(r.x)+r.width);
	const int64_t y1=std::min<int64_t>(kHeight,int64_t(r.y)+r.height);
	if (x0>=x1 || y0>=y1) return true;
	auto& data=*fData;
	data.left=std::min(data.left,uint32_t(x0));
	data.top=std::min(data.top,uint32_t(y0));
	data.right=std::max(data.right,uint32_t(x1));
	data.bottom=std::max(data.bottom,uint32_t(y1));
	for (uint32_t y=uint32_t(y0);y<uint32_t(y1);++y)
		data.range(y,uint32_t(x0),uint32_t(x1),true);
	return true;
}

Present ScreenDamage::present(Surface src,Surface dst,unsigned rotation,
	int64_t nowUs,int64_t intervalUs)
{
	if (!fData || !validPair(src,dst) || !supported(src,dst,rotation)
		|| nowUs<0 || nowUs<fLast
		|| intervalUs<=0 || nowUs>INT64_MAX-intervalUs) return Present::Invalid;
	const uintptr_t a=uintptr_t(src.pixels),b=uintptr_t(dst.pixels);
	auto& data=*fData;
	if (data.angle && (data.source!=a || data.front!=b || data.pitch!=src.pitch
			|| data.angle!=rotation) && !data.full())
		return Present::Invalid;
	fLast=nowUs;
	if (data.top==kHeight) return Present::Empty;
	if (nowUs<fDue) return Present::Deferred;
	const auto next=Run002NextTimerFrame(fDue,nowUs,intervalUs);
	if (!next) return Present::Invalid;
	flush(src,dst,rotation);
	data.source=a; data.front=b; data.pitch=src.pitch; data.angle=rotation;
	fDue=next;
	return Present::Published;
}

void ScreenDamage::flush(Surface src,Surface dst,unsigned rotation)
{
	auto& data=*fData;
	for (uint32_t y=data.top;y<data.bottom;++y) {
		for (uint32_t x=data.left;x<data.right;) {
			x=data.nextBit(x,y,true);
			if (x==data.right) break;
			const uint32_t stop=data.nextBit(x+1,y,false);
			uint32_t end=y+1;
			while (end<data.bottom && data.contains(end,x,stop)) ++end;
			data.rotate(src,dst,rotation==90,x,y,stop,end);
			for (uint32_t j=y;j<end;++j) data.range(j,x,stop,false);
			fPublished+=uint64_t(stop-x)*(end-y);
			x=stop;
		}
	}
	data.left=kWidth; data.top=kHeight; data.right=data.bottom=0;
}

DesktopQueue::Transfer DesktopQueue::presentCompleted(Surface logical,Surface front,
	unsigned rotation,uint64_t generation,Completion completion,const Rect* rects,
	size_t count,Receipt& receipt)
{
	// Serialized by the display owner. Never mix externally completed
	// regions with pending damage from a borrowed drawing surface.
	if (!generation || generation<fGeneration || fSerial || fRenderer.active()
		|| fState!=State::Idle) return Transfer::Held;
	fExternal=true;
	if (generation!=fGeneration) {
		fGeneration=generation;
		fFront=0;
	}
	if (!completion.cpuComplete || completion.generation!=generation
		|| !validPair(logical,front) || !count || !rects) return Transfer::Held;
	if (fFront && (fFront!=uintptr_t(front.pixels) || fRotation!=rotation
			|| fSource!=uintptr_t(logical.pixels) || fPitch!=logical.pitch))
		return Transfer::Held;
	// Validate the whole region before allowing either copy path. Coordinates
	// are already clipped by CopyBackToFront, including the cursor hole.
	for (size_t i=0;i<count;++i) {
		const auto& r=rects[i];
		if (!r.width || !r.height || r.x<0 || r.y<0 || int64_t(r.x)+r.width>logical.width
			|| int64_t(r.y)+r.height>logical.height) return Transfer::Held;
	}
	if (!fDamage.ready() || !supported(logical,front,rotation)) return Transfer::Fallback;
	fFront=uintptr_t(front.pixels);
	fSource=uintptr_t(logical.pixels);
	fPitch=logical.pitch;
	fRotation=rotation;
	// No second pacing clock. The compositor already waited for this frame.
	// A single rectangle needs neither a bitset walk nor a redraw of holes.
	if (count==1) {
		const Rect r=*rects;
		fDamage.fData->rotate(logical,front,rotation==90,r.x,r.y,r.x+r.width,r.y+r.height);
		receipt={Present::Published,uint64_t(r.width)*r.height};
		fDamage.fPublished+=receipt.pixels;
	} else {
		const auto before=fDamage.publishedPixels();
		for (size_t i=0;i<count;++i) fDamage.add(rects[i]);
		fDamage.flush(logical,front,rotation);
		receipt={Present::Published,fDamage.publishedPixels()-before};
	}
	return Transfer::Published;
}

bool DesktopQueue::open()
{
	return !fExternal && !fSerial && fState==State::Idle && fRenderer.open();
}

bool DesktopQueue::current(Ticket ticket) const
{
	return ticket.owner==this && ticket.serial && ticket.serial==fSerial;
}

bool DesktopQueue::begin(Surface logical,uint64_t generation,Ticket& ticket)
{
	if (fExternal || fState!=State::Idle || !fDamage.ready() || fSerial==UINT64_MAX
		|| !generation || generation<fGeneration || !logical.valid()
		|| logical.width!=kWidth || logical.height!=kHeight) return false;
	if (generation==fGeneration) {
		if (fSource!=uintptr_t(logical.pixels) || fPitch!=logical.pitch) return false;
	} else {
		// Even a remap to the very same virtual addresses invalidates the
		// previous front contents. Initialize every visible pixel once.
		if (!fDamage.add({0,0,kWidth,kHeight})) return false;
		fGeneration=generation;
		fSource=uintptr_t(logical.pixels);
		fPitch=logical.pitch;
		fFront=0;
	}
	fLogical=logical;
	ticket={this,++fSerial};
	fState=State::Drawing;
	return true;
}

bool DesktopQueue::fill(Ticket ticket,Rect rect,uint32_t color)
{
	return current(ticket) && fState==State::Drawing
		&& fRenderer.fill(fLogical,rect,color,&fDamage);
}

bool DesktopQueue::copy(Ticket ticket,int32_t dx,int32_t dy,Surface source,Rect rect,
	uint8_t opacity)
{
	return current(ticket) && fState==State::Drawing
		&& fRenderer.composite(fLogical,dx,dy,source,rect,opacity,&fDamage);
}

bool DesktopQueue::submit(Ticket ticket)
{
	if (!current(ticket) || fState!=State::Drawing) return false;
	// All drawing, including any verified readback or CPU fallback, is
	// synchronous. The consumer acquires this exact set of pixel stores.
	fState.store(State::Ready,std::memory_order_release);
	return true;
}

bool DesktopQueue::cancel(Ticket ticket)
{
	if (!current(ticket)) return false;
	// Race for exclusive access with the display thread. Never revoke a
	// live reader. The next frame inherits any unpresented damage.
	State expected=State::Ready;
	if (!fState.compare_exchange_strong(expected,State::Idle)) {
		if (expected!=State::Drawing) return false;
		fState=State::Idle;
	}
	fLogical={};
	return true;
}

Present DesktopQueue::present(Surface front,uint64_t generation,unsigned rotation,
	int64_t nowUs,int64_t intervalUs)
{
	State expected=State::Ready;
	if (!fState.compare_exchange_strong(expected,State::Presenting))
		return Present::Empty;
	Present result=Present::Invalid;
	const uint64_t before=fDamage.publishedPixels();
	if (generation==fGeneration && (!fFront
			|| (fFront==uintptr_t(front.pixels) && fRotation==rotation)))
		result=fDamage.present(fLogical,front,rotation,nowUs,intervalUs);
	if (result==Present::Published || result==Present::Empty) {
		fFront=uintptr_t(front.pixels);
		fRotation=rotation;
		fReceipt={result,fDamage.publishedPixels()-before};
		// Includes Run002FinishFrontTile for streamed stores. This is a
		// CPU handoff only. It carries no scanout or GPU completion proof.
		fState.store(State::Done,std::memory_order_release);
	} else fState.store(State::Ready,std::memory_order_release);
	return result;
}

bool DesktopQueue::reclaim(Ticket ticket,Receipt& receipt)
{
	if (!current(ticket) || fState.load(std::memory_order_acquire)!=State::Done)
		return false;
	receipt=fReceipt;
	fLogical={};
	fState=State::Idle;
	return true;
}

bool DesktopQueue::close()
{
	if (fState!=State::Idle && fState!=State::Closed) return false;
	fState=State::Closed;
	return fRenderer.close();
}
} // namespace n150_render
