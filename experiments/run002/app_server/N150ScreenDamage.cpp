// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include "Run002FrameClock.h"
#include "Run002StageTile.h"

#include <algorithm>
#include <new>
#include <string.h>

namespace n150_render {
namespace {
constexpr uint32_t kWidth=1920,kHeight=1200,kCols=256,kRows=8;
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
// fixed at 288000 bytes and 8192 bytes regardless of rectangle count.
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
#if defined(__SSE2__)
	// A 4x4 transpose. For 270 degrees load from the left edge and
	// reverse the output rows. Only the aligned full-line path streams.
	enum class Target { Tile, Front, Stream };
	template<bool clockwise,Target target,unsigned rowCount=kRows>
	static inline void quad(const uint8_t* src,ptrdiff_t colStep,uint8_t* out,
		unsigned r,unsigned c) {
		const auto* s=src+ptrdiff_t(c)*colStep+4*r;
		const auto load=[&](unsigned i) {
			return _mm_loadu_si128(reinterpret_cast<const __m128i*>(s+ptrdiff_t(i)*colStep));
		};
		const auto a=load(0),b=load(1),d=load(2),e=load(3);
		const auto l0=_mm_unpacklo_epi32(a,b),h0=_mm_unpackhi_epi32(a,b);
		const auto l1=_mm_unpacklo_epi32(d,e),h1=_mm_unpackhi_epi32(d,e);
		const auto store=[&](__m128i v,unsigned i) {
			const auto y=clockwise ? r+i:rowCount-1-r-i;
			const auto pitch=target==Target::Tile ? kCols:kHeight;
			auto* dst=reinterpret_cast<__m128i*>(out+4*(y*pitch+c));
			if constexpr (target==Target::Stream) _mm_stream_si128(dst,v);
			else _mm_storeu_si128(dst,v);
		};
		store(_mm_unpacklo_epi64(l0,l1),0);
		store(_mm_unpackhi_epi64(l0,l1),1);
		store(_mm_unpacklo_epi64(h0,h1),2);
		store(_mm_unpackhi_epi64(h0,h1),3);
	}

	template<bool clockwise>
	static void transpose(const uint8_t* src,ptrdiff_t colStep,uint32_t* out) {
		static_assert(kRows==8 && kCols==256,"whole 8x256 tile");
		if (!clockwise) src-=4*(kRows-1);
		for (unsigned c=0;c<kCols;c+=4)
			for (unsigned r=0;r<kRows;r+=4)
				quad<clockwise,Target::Tile>(src,colStep,reinterpret_cast<uint8_t*>(out),r,c);
	}

	// supported() requires exactly 1200 pixels per front row. Complete
	// four adjacent rows before starting four more write-combining streams.
	// Keep the single publication fence in finishFront() after all rectangles.
	template<bool clockwise,Target target,unsigned rowCount>
	static void frontRows(const uint8_t* src,ptrdiff_t colStep,uint8_t* dst,uint32_t span,
		uint32_t block) {
		static_assert(target!=Target::Tile,"front stores only");
		static_assert(kHeight%16==0 && kCols%16==0,"whole cache lines");
		static_assert(rowCount==4 || rowCount==8,"complete quad rows");
		if (!clockwise) src-=4*(rowCount-1);
		for (uint32_t k=0;k<span;k+=block) {
			const auto end=std::min(span,k+block);
			for (unsigned r=0;r<rowCount;r+=4)
				for (uint32_t c=k;c<end;c+=4)
					quad<clockwise,target,rowCount>(src,colStep,dst,r,c);
		}
	}
	template<unsigned rowCount>
	void directRows(const uint8_t* line,ptrdiff_t colStep,ptrdiff_t rowStep,
		uint8_t* target,uint32_t frontPitch,bool clockwise,uint32_t height,uintptr_t base) {
		// For short scrolls or partial cache lines, use ordinary stores
		// to copy each complete quad. The staged tail never extends
		// into adjacent clean pixels or a streaming store.
		const auto edge=[&](uint32_t offset,uint32_t count) {
			if (count>=4) {
				const uint32_t span=count&~3u;
				const auto* input=line+ptrdiff_t(offset)*colStep;
				auto* output=target+offset*4;
				if (clockwise) frontRows<true,Target::Front,rowCount>(input,colStep,output,span,kCols);
				else frontRows<false,Target::Front,rowCount>(input,colStep,output,span,kCols);
				offset+=span;
				count-=span;
			}
			if (!count) return;
			Run002StageQuarterTurn(line+ptrdiff_t(offset)*colStep,
				colStep,rowStep,count,rowCount,tile,kCols);
			for (uint32_t i=0;i<rowCount;++i)
				Run002StoreFrontRow(target+size_t(i)*frontPitch+offset*4,tile+i*kCols,count);
		};
		if (height<128) {
			edge(0,height);
			return;
		}
		// Stream only whole aligned cache lines from 512 bytes.
		const uint32_t prefix=((64-(base&63))&63)/4;
		const uint32_t span=(height-prefix)&~15u;
		edge(0,prefix);
		const auto* src0=line+ptrdiff_t(prefix)*colStep;
		// Reuse the same source lines for the next four rows.
		// Leave the large-rectangle path at its original width.
		const uint32_t block=height<kCols ? 32u:kCols;
		if (clockwise) frontRows<true,Target::Stream,rowCount>(src0,colStep,target+prefix*4,span,block);
		else frontRows<false,Target::Stream,rowCount>(src0,colStep,target+prefix*4,span,block);
		edge(prefix+span,height-prefix-span);
		return;
	}

#endif
	template<unsigned columns>
	static void shortRows(const uint8_t* src,ptrdiff_t colStep,ptrdiff_t rowStep,
		uint8_t* target,uint32_t frontPitch,uint32_t rows) {
		for (uint32_t r=0;r<rows;++r) {
			const auto* line=src+ptrdiff_t(r)*rowStep;
			uint32_t pixels[columns];
			for (unsigned c=0;c<columns;++c)
				memcpy(pixels+c,line+ptrdiff_t(c)*colStep,4);
			Run002StoreFrontRow(target+size_t(r)*frontPitch,pixels,columns);
		}
	}
	void rotate(Surface src,Surface dst,bool clockwise,uint32_t x0,uint32_t y0,
		uint32_t x1,uint32_t y1) {
		// 90: (x,y) -> (1199-y,x). 270: (x,y) -> (y,1919-x).
		const uint32_t dx=clockwise ? kHeight-y1:y0,dy=clockwise ? x0:kWidth-x1;
		const ptrdiff_t colStep=clockwise ? -ptrdiff_t(src.pitch):ptrdiff_t(src.pitch);
		const ptrdiff_t rowStep=clockwise ? 4:-4;
		const auto* origin=src.pixels+size_t(clockwise ? y1-1:y0)*src.pitch
			+size_t(clockwise ? x0:x1-1)*4;
		// Thin horizontal damage (caret, borders, resize outlines) produces
		// one to three adjacent front pixels per row. Avoid the general tile
		// transposition and its padded scratch layout for these tiny runs.
		if (y1-y0<=3) {
			auto* target=dst.pixels+size_t(dy)*dst.pitch+dx*4;
			switch (y1-y0) {
				case 1: shortRows<1>(origin,colStep,rowStep,target,dst.pitch,x1-x0); break;
				case 2: shortRows<2>(origin,colStep,rowStep,target,dst.pitch,x1-x0); break;
				case 3: shortRows<3>(origin,colStep,rowStep,target,dst.pitch,x1-x0); break;
			}
			return;
		}
		// Supported front pitch is a multiple of 64. End the first
		// fragment on a cache line so every interior streaming store
		// covers a full line. A non-pixel alignment keeps the old split.
		const auto base=uintptr_t(dst.pixels)+size_t(dx)*4;
		const uint32_t first=kCols-((base&3) ? 0u:uint32_t((base>>2)&15));
		for (uint32_t r=0;r<x1-x0;) {
			const uint32_t rows=std::min(kRows,x1-x0-r);
#if defined(__SSE2__)
			if (rows>=4 && y1-y0>=4 && !(base&3)) {
				const auto* line=origin+ptrdiff_t(r)*rowStep;
				auto* target=dst.pixels+size_t(dy+r)*dst.pitch+dx*4;
				// Complete a final four-row group directly, without staging
				// resize stripes or the 4-7 row remainder of a larger region.
				// Only 1-3 remaining rows use the existing bounded tile.
				const uint32_t direct=rows&~3u;
				if (direct==8) directRows<8>(line,colStep,rowStep,target,dst.pitch,clockwise,y1-y0,base);
				else directRows<4>(line,colStep,rowStep,target,dst.pitch,clockwise,y1-y0,base);
				r+=direct;
				continue;
			}
#endif
			for (uint32_t c=0;c<y1-y0;) {
				const uint32_t cols=!c && y1-y0>kCols ? first:std::min(kCols,y1-y0-c);
				const auto* src0=origin+ptrdiff_t(c)*colStep+ptrdiff_t(r)*rowStep;
#if defined(__SSE2__)
				if (cols==kCols && rows==kRows) {
					if (clockwise) transpose<true>(src0,colStep,tile);
					else transpose<false>(src0,colStep,tile);
				} else
#endif
					Run002StageQuarterTurn(src0,colStep,rowStep,cols,rows,tile,kCols);
				for (uint32_t i=0;i<rows;++i)
					Run002StoreFrontRow(dst.pixels+size_t(dy+r+i)*dst.pitch+(dx+c)*4,
						tile+i*kCols,cols);
				c+=cols;
			}
			r+=rows;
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
	// A complete damage rectangle supersedes the old bitset. Bulk
	// initialization is exact, regardless of earlier partial damage.
	if (x0==0 && y0==0 && x1==kWidth && y1==kHeight) {
		memset(data.dirty,0xff,sizeof(data.dirty));
	} else {
		for (uint32_t y=uint32_t(y0);y<uint32_t(y1);++y)
			data.range(y,uint32_t(x0),uint32_t(x1),true);
	}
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
	// The exact bitset, not just its bounding box, authorizes this
	// full-panel fast path. Cursor exclusions or holes take the normal
	// sparse path. Use the same rotated stores and publication fence.
	if (data.full()) {
		data.rotate(src,dst,rotation==90,0,0,kWidth,kHeight);
		memset(data.dirty,0,sizeof(data.dirty));
		pixels=uint64_t(kWidth)*kHeight;
	} else for (uint32_t y=data.top;y<data.bottom;++y) {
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

// Keep the last committed output and the in-flight source in different
// arrays within the queue. These are CPU shadows, never pinned pages or
// GPU addresses. Only the two original 8 KiB device handles cross render-v1.
struct DesktopQueue::Scroll {
	static constexpr uint32_t capacity=DesktopQueue::scrollCapacity;
	uint32_t* image[2]{};
	uint32_t size[2]{},payload[capacity],index[capacity];
	unsigned next=0;
	~Scroll() { delete[] image[0]; delete[] image[1]; }
	// Keep the previous committed image intact if growing the spare fails.
	bool reserve(uint32_t n) {
		if (size[next]>=n) return true;
		const auto want=std::max(n,capacity);
		auto* data=new(std::nothrow) uint32_t[want];
		if (!data) return false;
		delete[] image[next];
		image[next]=data;
		size[next]=want;
		return true;
	}
	uint64_t cachedGeneration=0;
	Rect source{},previous{};
	int32_t dx=0,dy=0;
	uint32_t cursor=0,fresh=0,loads=0;
	Counts priorCounts{};
	Traffic priorTraffic{};
	bool wasActive=false;
};

DesktopQueue::~DesktopQueue() { delete fScroll; delete[] fPacked; }
bool DesktopQueue::active() const
{
	return fStep!=Step::Idle ? fScroll->wasActive : fRenderer.active();
}
Counts DesktopQueue::counts() const
{
	return fStep!=Step::Idle ? fScroll->priorCounts : fRenderer.counts();
}
Traffic DesktopQueue::traffic() const
{
	return fStep!=Step::Idle ? fScroll->priorTraffic : fRenderer.traffic();
}

bool DesktopQueue::prepareScroll(Surface logical,Surface front,unsigned rotation,
	uint64_t generation,Rect source,int32_t dx,int32_t dy,int64_t nowUs,ScrollTicket& ticket,
	ScrollMode mode)
{
	if (mode!=ScrollMode::Exhaustive && (mode!=ScrollMode::Bounded
		|| uint64_t(source.width)*source.height>scrollCapacity)) return false;
	if (fScrollSerial==UINT64_MAX || nowUs<0 || !supported(logical,front,rotation)
		|| !canReadCompleted(logical,front,rotation,generation,{generation,true})
		|| !source.width || !source.height || source.x<0 || source.y<0
		|| int64_t(source.x)+source.width>logical.width
		|| int64_t(source.y)+source.height>logical.height
		|| dx<0 || dy<0 || int64_t(dx)+source.width>logical.width
		|| int64_t(dy)+source.height>logical.height
		|| (dx==source.x && dy==source.y)) return false;
	if (!fRenderer.active() && (!fProbesLeft || fRenderer.fAttempted
		|| (fLastProbe>=0 && nowUs-fLastProbe<1000000))) return false;
	if (!fScroll) fScroll=new(std::nothrow) Scroll;
	if (!fScroll || !fScroll->reserve(source.width*source.height)) return false;
	auto& job=*fScroll;
	job.priorCounts=fRenderer.counts();
	job.priorTraffic=fRenderer.traffic();
	job.wasActive=fRenderer.active();
	if (!job.wasActive) {
		--fProbesLeft;
		fLastProbe=nowUs;
		if (fRenderer.fUpload==TiledRenderer::Upload::Reuse)
			fRenderer.fUpload=TiledRenderer::Upload::Packed;
	}
	job.source=source;
	job.dx=dx;
	job.dy=dy;
	job.cursor=job.fresh=job.loads=0;
	for (uint32_t y=0;y<source.height;++y)
		memcpy(job.image[job.next]+y*source.width,
			logical.pixels+size_t(source.y+y)*logical.pitch+source.x*4,source.width*4);
	fExternal=true;
	fGeneration=generation;
	fSource=uintptr_t(logical.pixels);
	fPitch=logical.pitch;
	fFront=uintptr_t(front.pixels);
	fRotation=rotation;
	ticket={this,++fScrollSerial};
	fStep.store(Step::Pending,std::memory_order_release);
	return true;
}

DesktopQueue::Progress DesktopQueue::advanceScroll(ScrollTicket ticket)
{
	Step expected=Step::Pending;
	if (ticket.owner!=this || !ticket.serial
		|| !fStep.compare_exchange_strong(expected,Step::Running))
		return Progress::Rejected;
	if (ticket.serial!=fScrollSerial) {
		fStep=Step::Pending;
		return Progress::Rejected;
	}
	auto& job=*fScroll;
	if (!fRenderer.active() && !fRenderer.openReady()) {
		fStep=Step::Failed;
		return Progress::Failed;
	}
	auto* pixels=job.image[job.next];
	const auto* cache=job.image[job.next^1];
	const Rect r=job.source,old=job.previous;
	const uint32_t n=r.width*r.height;
	const bool reuse=job.cachedGeneration==fGeneration;
	uint32_t used=0;
	if (!reuse) {
		used=std::min(n-job.cursor,Scroll::capacity);
		memcpy(job.payload,pixels+job.cursor,used*4);
		job.cursor+=used;
	}
	while (reuse && job.cursor<n && used<Scroll::capacity) {
		// Eliminate unchanged rows before looking for sparse edits. A
		// previous destination may also move back under the source.
		// Compare actual bytes, never just position or a digest.
		const auto at=job.cursor;
		const uint32_t col=at%r.width,row=at/r.width;
		const uint32_t x=r.x+col-old.x,y=r.y+row-old.y;
		const auto span=r.width-col,limit=old.width*old.height;
		if ((span<=limit && at<=limit-span && !memcmp(pixels+at,cache+at,span*4))
			|| (y<old.height && span<=old.width && x<=old.width-span
				&& !memcmp(pixels+at,cache+y*old.width+x,span*4))) {
			job.cursor+=span;
			continue;
		}
		while (job.cursor<at+span && used<Scroll::capacity) {
			const auto i=job.cursor++;
			const uint32_t u=x+(i-at);
			if ((u<old.width && y<old.height && pixels[i]==cache[y*old.width+u])
				|| (i<limit && pixels[i]==cache[i])) continue;
			job.index[used]=i;
			job.payload[used++]=pixels[i];
		}
	}
	if (used) {
		if (!fRenderer.copyPacked(job.payload,used)) {
			fStep=Step::Failed;
			return Progress::Failed;
		}
		if (reuse) {
			for (uint32_t i=0;i<used;++i) pixels[job.index[i]]=job.payload[i];
		} else memcpy(pixels+job.cursor-used,job.payload,used*4);
		job.fresh+=used;
		++job.loads;
	}
	if (job.cursor<n) {
		fStep=Step::Pending;
		return Progress::More;
	}
	fStep.store(Step::Ready,std::memory_order_release);
	return Progress::Ready;
}

bool DesktopQueue::cancelScroll(ScrollTicket ticket)
{
	if (ticket.owner!=this || !ticket.serial || ticket.serial!=fScrollSerial) return false;
	auto state=fStep.load();
	if (state==Step::Idle || state==Step::Running
		|| !fStep.compare_exchange_strong(state,Step::Idle)) return false;
	++fRenderer.fTraffic.discardedScrolls;
	return true;
}

bool DesktopQueue::acceptScroll(ScrollTicket ticket,Surface logical,Surface front,
	unsigned rotation,uint64_t generation,Rect source,int32_t dx,int32_t dy)
{
	if (fStep.load(std::memory_order_acquire)!=Step::Ready || ticket.owner!=this
		|| ticket.serial!=fScrollSerial || generation!=fGeneration || rotation!=fRotation
		|| !validPair(logical,front) || !supported(logical,front,rotation)
		|| uintptr_t(logical.pixels)!=fSource || logical.pitch!=fPitch
		|| uintptr_t(front.pixels)!=fFront) return false;
	auto& job=*fScroll;
	const auto& r=job.source;
	if (dx!=job.dx || dy!=job.dy || source.x!=r.x || source.y!=r.y
		|| source.width!=r.width || source.height!=r.height) return false;
	const auto* result=job.image[job.next];
	// Recheck the whole source before the first destination store. A
	// concurrent Painter edit between snapshot and publication wins.
	for (uint32_t y=0;y<r.height;++y) {
		if (memcmp(logical.pixels+size_t(r.y+y)*logical.pitch+r.x*4,
				result+y*r.width,r.width*4)) {
			cancelScroll(ticket);
			return false;
		}
	}
	for (uint32_t y=0;y<r.height;++y)
		memcpy(logical.pixels+size_t(dy+y)*logical.pitch+dx*4,result+y*r.width,r.width*4);
	job.previous={dx,dy,r.width,r.height};
	job.cachedGeneration=generation;
	job.next^=1;
	const uint32_t reused=r.width*r.height-job.fresh;
	fRenderer.fCounts.verifiedTiles+=job.loads;
	fRenderer.fCounts.verifiedPixels+=job.fresh;
	fRenderer.fCounts.cpuPixels+=reused;
	fRenderer.fCounts.cpuTiles+=(reused+Scroll::capacity-1)/Scroll::capacity;
	++fRenderer.fTraffic.preparedScrolls;
	fRenderer.fTraffic.cachedScrollPixels+=reused;
	fStep=Step::Idle;
	return true;
}

bool DesktopQueue::canReadCompleted(Surface logical,Surface front,unsigned rotation,
	uint64_t generation,Completion completion) const
{
	if (fStep!=Step::Idle || !generation || generation<fGeneration || fSerial || (!fExternal && fRenderer.active())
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
	Rect source,int32_t dx,int32_t dy,const uint32_t* color,int64_t nowUs,
	const ScrollTicket* prepared)
{
	if (prepared) return !color && nowUs>=0 && acceptScroll(*prepared,logical,front,
		rotation,generation,source,dx,dy);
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
	constexpr unsigned maxSyncTiles=TiledRenderer::maxSyncTiles; // at most 128 KiB per staging side
	const bool large=!linear && columns*rows>maxSyncTiles
		&& (!color || fRenderer.fUpload==TiledRenderer::Upload::Full);
	if (large && !fRenderer.active() && (color || fRenderer.fAttempted))
		return false; // stock fill or terminal device failure, no probe

	// The compositor owns damage and the frame lifetime. Do not mix this
	// synchronous client with the borrowed-surface ticket protocol.
	fExternal=true;
	if (!large && !fRenderer.active()) {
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
	// Count CPU work for every committed copy, including a tile
	// replicated in RAM or a suffix after a missed reply. Fills and
	// prepared cache hits have separate accounting. Stock drawing is
	// outside this queue and never inferred from a declined command.
	const auto cpuBefore=fRenderer.fCounts.cpuPixels;
	const auto finish=[&](bool done) {
		if (done && !color)
			fRenderer.fTraffic.cpuScrollPixels+=fRenderer.fCounts.cpuPixels-cpuBefore;
		return done;
	};
	if (linear) {
		// Freeze the whole stripe before scatter, including self-overlap.
		const TiledRenderer::Op op{!color,dx,dy,source,color ? *color:0};
		return finish(fRenderer.batch(logical,&op,1));
	}
	if (large) {
		// No command has been attempted. This client stays usable for
		// the next small job. Charge the row moves to CPU work.
		const bool done=fRenderer.draw(logical,dx,dy,color ? nullptr:&logical,source,
			color ? *color:0,255,nullptr,true);
		return finish(done);
	}
	// The ordinary Painter route cannot defer the drawing operation.
	// Pack ragged rectangles only when this saves at least two LOADs.
	// Keep the full source immutable with respect to the caller until
	// the last checked readback, including on a lost acknowledgement.
	const auto pixels=source.width*source.height;
	constexpr auto block=Scroll::capacity;
	if (!color && pixels<=block*maxSyncTiles && (pixels+block-1)/block+1<columns*rows) {
		if (!fPacked) fPacked=new(std::nothrow) uint32_t[block*maxSyncTiles];
		if (!fPacked) return false;
		for (uint32_t y=0;y<source.height;++y)
			memcpy(fPacked+y*source.width,
				logical.pixels+size_t(source.y+y)*logical.pitch+source.x*4,source.width*4);
		for (uint32_t i=0;i<pixels;i+=block) {
			const auto n=std::min(block,pixels-i);
			if (!fRenderer.copyPacked(fPacked+i,n)) {
				// Device::run never changes the packed source on failure.
				// All later bytes still come from the frozen source.
				fRenderer.fCounts.cpuPixels+=pixels-i;
				fRenderer.fCounts.cpuTiles+=(pixels-i+block-1)/block;
				break;
			}
			fRenderer.fCounts.verifiedPixels+=n;
			++fRenderer.fCounts.verifiedTiles;
		}
		for (uint32_t y=0;y<source.height;++y)
			memcpy(logical.pixels+size_t(dy+y)*logical.pitch+dx*4,
				fPacked+y*source.width,source.width*4);
		return finish(true);
	}
	// No ScreenDamage sink here. On a private tile failure the renderer
	// finishes from still-unread source pixels in scroll order on CPU.
	// The caller must not replay a partially verified scroll.
	return color ? fRenderer.fill(logical,source,*color)
		: finish(fRenderer.copy(logical,dx,dy,logical,source));
}

DesktopQueue::Transfer DesktopQueue::presentCompleted(Surface logical,Surface front,
	unsigned rotation,uint64_t generation,Completion completion,const Rect* rects,
	size_t count,Receipt& receipt)
{
	// Serialized by the display owner. Never mix externally completed
	// regions with pending damage from a borrowed drawing surface.
	if (fStep!=Step::Idle || !generation || generation<fGeneration || fSerial || (!fExternal && fRenderer.active())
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
	constexpr size_t directLimit=16;
	Rect pieces[directLimit];
	if (count<=directLimit) {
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
	// Cover a full frame batch, including several disjoint windows,
	// without building the 288000-byte union. Overlap still requires a
	// union so each front pixel is stored and counted exactly once.
	bool separate=count<=directLimit;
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
	if (fStep!=Step::Idle || (fState!=State::Idle && fState!=State::Closed)) return false;
	fState=State::Closed;
	return fRenderer.close();
}
} // namespace n150_render
