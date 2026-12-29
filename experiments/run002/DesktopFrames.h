// SPDX-License-Identifier: MIT
#ifndef RENKU_DESKTOP_FRAMES_H
#define RENKU_DESKTOP_FRAMES_H
#include "LargeBlt.h"
#include "BcsRing.h"
#include <string.h>
namespace n150_copy {
// All storage belongs to the serialized DMA owner. The three reference
// images and the immutable page-table copy have no GPU mappings.
struct DesktopFrames {
	FramePool pool{};
	uint8_t* shadow=nullptr;
	static constexpr size_t storage=3*kFrameBytes+kFrameTables*kGpuPage;
	// Keep the previous source and expected output until retainedReceipt()
	// accepts them. Only the now-unused poison is available for copy-in.
	bool second=false;
	uint8_t* reference() const { return shadow ? shadow+(second?2:0)*kFrameBytes:nullptr; }
	uint8_t* spare() const { return shadow ? shadow+(second?0:2)*kFrameBytes:nullptr; }
	// This plan lives in the CPU owner, outside the GPU address space.
	// Keep checked coordinates, never a caller pointer or a ring operand.
	struct Span { uint32_t offset,bytes,rows; };
	struct {
		uint32_t count=0,pitch=0;
		Span spans[kMaxBltBatch]{};
	} readback{};
	bool match(bool before) const {
		return shadow && !memcmp(pool.tables.cpu,shadow+3*kFrameBytes,kFrameTables*kGpuPage)
			&& !memcmp(pool.source.cpu,reference(),kFrameBytes)
			&& !memcmp(pool.destination.cpu,before ? spare():shadow+kFrameBytes,kFrameBytes);
	}
	bool stage(const FrameList& list,const void* input) {
		if (!input || !shadow || !list.count || list.count>kMaxBltBatch
			|| (list.regionOutput && input!=spare())
			|| memcmp(pool.tables.cpu,shadow+3*kFrameBytes,kFrameTables*kGpuPage)) return false;
		// packFrame must have checked geometry and disjointness already.
		// CopyJob has now rechecked and retired the previous proof. Swap
		// roles only here, after all preflight and rearm checks. A partial
		// user copy never reaches this point and cannot erase a receipt.
		if (input==spare()) second=!second;
		else if (input!=reference()) memcpy(reference(),input,kFrameBytes);
		const auto* srcPixels=reference();
		memcpy(pool.source.cpu,srcPixels,kFrameBytes);
		// Copy only the gaps into the two verification images. Both
		// destinations are overwritten inside each rect, so a full-frame
		// operation no longer copies 18,432,000 bytes just to discard them.
		// Preserve input order for equal X (they occupy distinct rows).
		unsigned order[kMaxBltBatch];
		for (unsigned i=0;i<list.count;++i) {
			unsigned at=i;
			while (at && list.rect[order[at-1]].x>list.rect[i].x) {
				order[at]=order[at-1];
				--at;
			}
			order[at]=i;
		}
		auto* const result=shadow+kFrameBytes;
		auto* const initial=spare();
		size_t next=0;
		const auto gap=[&](size_t end) {
			if (next<end) {
				memcpy(result+next,srcPixels+next,end-next);
				memcpy(initial+next,srcPixels+next,end-next);
			}
		};
		for (unsigned y=0;y<list.height;++y) {
			for (unsigned i=0;i<list.count;++i) {
				const auto& r=list.rect[order[i]];
				if (y<r.y || y-r.y>=r.h) continue;
				const size_t dst=4*(y*list.width+r.x);
				const size_t src=4*((r.fromY+(y-r.y))*list.width+r.fromX);
				gap(dst);
				auto* expected=reinterpret_cast<uint32_t*>(result+dst);
				auto* poison=reinterpret_cast<uint32_t*>(initial+dst);
				if (r.op==BltOperation::Copy) {
					memcpy(expected,srcPixels+src,r.w*4);
					for (unsigned x=0;x<r.w;++x) poison[x]=~expected[x];
				} else {
					for (unsigned x=0;x<r.w;++x) {
						expected[x]=r.color;
						poison[x]=~r.color;
					}
				}
				next=dst+4*r.w;
			}
		}
		gap(kFrameBytes);
		memcpy(pool.destination.cpu,spare(),kFrameBytes);
		readback.count=0;
		if (list.regionOutput) {
			const auto pitch=list.width*4;
			unsigned total=0;
			for (unsigned i=0;i<list.count;++i) {
				const auto& r=list.rect[i];
				const bool whole=r.w==list.width;
				readback.spans[i]={r.y*pitch+4*r.x,whole ? pitch*r.h:4*r.w,
					whole ? 1u:r.h};
				total+=4*r.w*r.h;
			}
			// Each region costs a copy and a comparison, plus row
			// traversal. Beyond a third, prefer one linear copy.
			if (total<=kFrameBytes/3) {
				readback.count=list.count;
				readback.pitch=pitch;
			}
		}
		return true;
	}

	// Only after STOP and full match(false). The next retainedReceipt()
	// must still prove the entire DMA pair and tables before any copy-out.
	// REGIONS exposes only these spans. Do not copy the CPU reference as
	// the result, even if the two images have just compared equal.
	size_t capture(void* output) const {
		if (!output || !shadow || !pool.destination.cpu) return 0;
		if (!readback.count) {
			memcpy(output,pool.destination.cpu,kFrameBytes);
			return kFrameBytes;
		}
		if (output!=spare() || readback.count>kMaxBltBatch) return 0;
		const auto* dma=reinterpret_cast<const uint8_t*>(pool.destination.cpu);
		auto* cpu=static_cast<uint8_t*>(output);
		size_t copied=0;
		for (unsigned i=0;i<readback.count;++i) {
			const auto& s=readback.spans[i];
			size_t at=s.offset;
			for (unsigned row=0;row<s.rows;++row,at+=readback.pitch) {
				if (at>=kFrameBytes || s.bytes>kFrameBytes-at) return 0;
				memcpy(cpu+at,dma+at,s.bytes);
				if (memcmp(cpu+at,shadow+kFrameBytes+at,s.bytes)) return 0;
				copied+=s.bytes;
			}
		}
		return copied;
	}
};
inline bool desktopRing(RingInput input,uint32_t* ring,RingTails& tails,const FramePackets& p)
{
	static_assert(kPacketDwords==10 && kPairExtraWords==14);
	static_assert(kRingWords+(kMaxBltBatch-1)*kPairExtraWords<=kGpuPage/4);
	if (!p.count || p.count>kMaxBltBatch || !packBcsRing(input,ring,kGpuPage/4,tails)) return false;
	const unsigned extra=kPairExtraWords*(p.count-1);
	memmove(ring+22+extra,ring+22,(kRingWords-22)*sizeof(uint32_t));
	for (unsigned i=0;i<p.count;++i) {
		auto* at=ring+12+kPairExtraWords*i;
		memcpy(at,p.data[i],kPacketDwords*sizeof(uint32_t));
		if (i+1<p.count) {
			at[10]=0x13000002; at[11]=at[12]=at[13]=0;
		}
	}
	tails.normal+=4*extra;
	tails.workaround+=4*extra;
	return true;
}
}
#endif
