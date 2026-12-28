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

void finishFront()
{
	// Even a short memcpy can write a WC front mapping. Order the whole
	// disjoint batch before publishing its receipt or redrawing the cursor.
#if defined(__SSE2__)
	Run002FinishFrontTile(true);
#else
	std::atomic_thread_fence(std::memory_order_seq_cst);
#endif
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
		for (uint32_t r=0;r<x1-x0;r+=kRows) {
			const uint32_t rows=std::min(kRows,x1-x0-r);
			for (uint32_t c=0;c<y1-y0;c+=kCols) {
				const uint32_t cols=std::min(kCols,y1-y0-c);
				Run002StageQuarterTurn(origin+ptrdiff_t(c)*colStep+ptrdiff_t(r)*rowStep,
					colStep,rowStep,cols,rows,tile,kCols);
				for (uint32_t i=0;i<rows;++i)
					Run002StoreFrontRow(dst.pixels+size_t(dy+r+i)*dst.pitch+(dx+c)*4,
						tile+i*kCols,cols);
			}
		}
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
	int64_t nowUs,int64_t intervalUs,const Rect* cursor)
{
	const Rect hole=cursor ? *cursor:Rect{};
	if (cursor && (!hole.width || !hole.height || hole.x<0 || hole.y<0
		|| int64_t(hole.x)+hole.width>kWidth
		|| int64_t(hole.y)+hole.height>kHeight)) return Present::Invalid;
	if (!fData || !validPair(src,dst) || !supported(src,dst,rotation)
		|| nowUs<0 || nowUs<fLast
		|| intervalUs<=0 || nowUs>INT64_MAX-intervalUs) return Present::Invalid;
	const uintptr_t a=uintptr_t(src.pixels),b=uintptr_t(dst.pixels);
	auto& data=*fData;
	if (data.angle && (data.source!=a || data.front!=b || data.pitch!=src.pitch
			|| data.angle!=rotation) && !data.full())
		return Present::Invalid;
	fLast=nowUs;
	if (data.top==kHeight && !cursor) return Present::Empty;
	if (nowUs<fDue) return Present::Deferred;
	const auto next=Run002NextTimerFrame(fDue,nowUs,intervalUs);
	if (!next) return Present::Invalid;
	// All failure and deferral decisions precede any dirty bit changes.
	if (cursor) {
		for (uint32_t y=hole.y;y<hole.y+hole.height;++y)
			data.range(y,hole.x,hole.x+hole.width,false);
	}
	const auto before=fPublished;
	flush(src,dst,rotation);
	// The display owner draws this cursor. Requeue the entire footprint,
	// not only its intersection with what the producer changed.
	if (cursor) add(hole);
	data.source=a; data.front=b; data.pitch=src.pitch; data.angle=rotation;
	fDue=next;
	return before==fPublished ? Present::Empty : Present::Published;
}

void ScreenDamage::flush(Surface src,Surface dst,unsigned rotation)
{
	auto& data=*fData;
	uint64_t pixels=0;
	for (uint32_t y=data.top;y<data.bottom;++y) {
		for (uint32_t x=data.left;x<data.right;) {
			x=data.nextBit(x,y,true);
			if (x==data.right) break;
			const uint32_t stop=data.nextBit(x+1,y,false);
			uint32_t end=y+1;
			while (end<data.bottom && data.contains(end,x,stop)) ++end;
			data.rotate(src,dst,rotation==90,x,y,stop,end);
			for (uint32_t j=y;j<end;++j) data.range(j,x,stop,false);
			pixels+=uint64_t(stop-x)*(end-y);
			x=stop;
		}
	}
	if (pixels) {
		finishFront();
		fPublished+=pixels;
	}
	data.left=kWidth; data.top=kHeight; data.right=data.bottom=0;
}

bool DesktopQueue::canReadCompleted(Surface logical,Surface front,unsigned rotation,
	uint64_t generation,Completion completion) const
{
	if (!generation || generation<fGeneration || fSerial || (!fExternal && fRenderer.active())
		|| fState!=State::Idle || !completion.cpuComplete
		|| completion.generation!=generation || !validPair(logical,front))
		return false;
	if ((rotation==90 || rotation==270)
		&& (front.width!=logical.height || front.height!=logical.width)) return false;
	// A change of shape can otherwise slip through as an unsupported layout
	// and enable a stock copy against the old binding.
	return generation!=fGeneration || !fFront || (supported(logical,front,rotation)
		&& fFront==uintptr_t(front.pixels) && fRotation==rotation
		&& fSource==uintptr_t(logical.pixels) && fPitch==logical.pitch);
}

bool DesktopQueue::tryBlt(Surface logical,Surface front,unsigned rotation,uint64_t generation,
	Rect source,int32_t dx,int32_t dy,const uint32_t* color,int64_t nowUs)
{
	if (nowUs<0 || !supported(logical,front,rotation)
		|| !canReadCompleted(logical,front,rotation,generation,{generation,true})
		|| !source.width || !source.height || source.x<0 || source.y<0
		|| int64_t(source.x)+source.width>logical.width
		|| int64_t(source.y)+source.height>logical.height
		|| dx<0 || dy<0 || int64_t(dx)+source.width>logical.width
		|| int64_t(dy)+source.height>logical.height
		|| (color && (dx!=source.x || dy!=source.y))) return false;

	// The two 8 KiB staging buffers are synchronous. Never expand one
	// desktop scroll into hundreds of round trips under the overlay lock.
	// This is an upper bound per request, not a frame-time guarantee.
	const unsigned columns=(source.width+63)/64,rows=(source.height+31)/32;
	const bool linear=columns*rows>1 && source.width*source.height<=64*32;
	constexpr unsigned maxSyncTiles=16; // at most 128 KiB per staging side
	const bool large=!linear && columns*rows>maxSyncTiles
		&& (!color || fRenderer.fUpload==TiledRenderer::Upload::Full);
	if (large && !fRenderer.active()) return false; // stock, no probe

	// The compositor owns damage and the frame lifetime. Do not mix this
	// synchronous client with the borrowed-surface ticket protocol.
	fExternal=true;
	if (!fRenderer.active()) {
		// A repaint never initiates ownership. Allow at most four spaced
		// queries per queue while waiting for an explicit START outside
		// drawing. Failed submissions and non-waiting errors are terminal.
		if (!fProbesLeft || (fLastProbe>=0 && nowUs-fLastProbe<1000000)) return false;
		--fProbesLeft;
		fLastProbe=nowUs;
		// Reuse a verified readback only inside this locked draw.
		if (fRenderer.fUpload==TiledRenderer::Upload::Reuse)
			fRenderer.fUpload=TiledRenderer::Upload::Packed;
		if (!fRenderer.openDevice(true)) return false;
	}
	fGeneration=generation;
	fSource=uintptr_t(logical.pixels);
	fPitch=logical.pitch;
	fFront=uintptr_t(front.pixels);
	fRotation=rotation;
	if (linear) {
		// Freeze the whole stripe before scatter, including self-overlap.
		const TiledRenderer::Op op{!color,dx,dy,source,color ? *color:0};
		return fRenderer.batch(logical,&op,1);
	}
	if (large) {
		// No command has been attempted. This client stays usable for
		// the next small job. Charge the row moves to CPU work.
		return fRenderer.draw(logical,dx,dy,color ? nullptr:&logical,source,
			color ? *color:0,255,nullptr,true);
	}
	// No ScreenDamage sink here. On a private tile failure the renderer
	// finishes from still-unread source pixels in scroll order on CPU.
	// The caller must not replay a partially verified scroll.
	return color ? fRenderer.fill(logical,source,*color)
		: fRenderer.copy(logical,dx,dy,logical,source);
}

DesktopQueue::Transfer DesktopQueue::presentCompleted(Surface logical,Surface front,
	unsigned rotation,uint64_t generation,Completion completion,const Rect* rects,
	size_t count,Receipt& receipt)
{
	// Serialized by the display owner. Never mix externally completed
	// regions with pending damage from a borrowed drawing surface.
	if (!generation || generation<fGeneration || fSerial || (!fExternal && fRenderer.active())
		|| fState!=State::Idle) return Transfer::Held;
	fExternal=true;
	if (generation!=fGeneration) {
		fGeneration=generation;
		fFront=0;
	}
	if (!canReadCompleted(logical,front,rotation,generation,completion)
		|| (count && !rects)) return Transfer::Held;
	// Snapshot descriptors used across front stores. The general union
	// consumes all descriptors before writing its first pixel.
	Rect pieces[4];
	if (count<=4) {
		for (size_t i=0;i<count;++i) pieces[i]=rects[i];
		rects=pieces;
	}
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
	// The cursor may cover the whole clip. Bind and validate it above
	// without reading anything or authorizing a fallback for stale data.
	if (!count) {
		receipt={Present::Empty,0,{},generation,0};
		return Transfer::Published;
	}
	// A rectangle minus the cursor is at most four disjoint pieces. Avoid
	// building a full bitset and scanning holes on this frequent path.
	bool separate=count<=4;
	for (size_t i=1;separate && i<count;++i) {
		const auto& a=rects[i];
		for (size_t j=0;j<i;++j) {
			const auto& b=rects[j];
			if (a.x<int64_t(b.x)+b.width && b.x<int64_t(a.x)+a.width
				&& a.y<int64_t(b.y)+b.height && b.y<int64_t(a.y)+a.height) {
				separate=false;
				break;
			}
		}
	}
	if (separate) {
		uint64_t pixels=0;
		for (size_t i=0;i<count;++i) {
			const Rect r=rects[i];
			fDamage.fData->rotate(logical,front,rotation==90,r.x,r.y,r.x+r.width,r.y+r.height);
			pixels+=uint64_t(r.width)*r.height;
		}
		finishFront();
		receipt={Present::Published,pixels,{},generation,0};
		fDamage.fPublished+=pixels;
	} else {
		const auto before=fDamage.publishedPixels();
		for (size_t i=0;i<count;++i) fDamage.add(rects[i]);
		fDamage.flush(logical,front,rotation);
		receipt={Present::Published,fDamage.publishedPixels()-before,{},generation,0};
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
	fCommands=0;
	ticket={this,++fSerial};
	fState=State::Drawing;
	return true;
}

void DesktopQueue::complete(Ticket ticket,const Counts& before,CommandReceipt* done)
{
	++fCommands;
	if (!done) return;
	const auto& after=fRenderer.counts();
	*done={ticket,fGeneration,fCommands,{after.verifiedTiles-before.verifiedTiles,
		after.verifiedPixels-before.verifiedPixels,after.cpuTiles-before.cpuTiles,
		after.cpuPixels-before.cpuPixels,after.backendFailures-before.backendFailures}};
}

bool DesktopQueue::fill(Ticket ticket,Rect rect,uint32_t color,CommandReceipt* done)
{
	if (!current(ticket) || fState!=State::Drawing || fCommands==UINT64_MAX) return false;
	const auto before=fRenderer.counts();
	if (!fRenderer.fill(fLogical,rect,color,&fDamage)) return false;
	complete(ticket,before,done);
	return true;
}

bool DesktopQueue::copy(Ticket ticket,int32_t dx,int32_t dy,Surface source,Rect rect,
	uint8_t opacity,CommandReceipt* done)
{
	if (!current(ticket) || fState!=State::Drawing || fCommands==UINT64_MAX) return false;
	const auto before=fRenderer.counts();
	if (!fRenderer.composite(fLogical,dx,dy,source,rect,opacity,&fDamage)) return false;
	complete(ticket,before,done);
	return true;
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
	int64_t nowUs,int64_t intervalUs,const Rect* cursor)
{
	State expected=State::Ready;
	if (!fState.compare_exchange_strong(expected,State::Presenting))
		return Present::Empty;
	Present result=Present::Invalid;
	const uint64_t before=fDamage.publishedPixels();
	if (generation==fGeneration && (!fFront
			|| (fFront==uintptr_t(front.pixels) && fRotation==rotation)))
		result=fDamage.present(fLogical,front,rotation,nowUs,intervalUs,cursor);
	if (result==Present::Published || result==Present::Empty) {
		fFront=uintptr_t(front.pixels);
		fRotation=rotation;
		fReceipt={result,fDamage.publishedPixels()-before,{this,fSerial},fGeneration,fCommands};
		// Includes the front fence even for small WC stores. This is a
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
