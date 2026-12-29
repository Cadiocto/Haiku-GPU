// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_LARGE_BLT_H
#define RENKU_RUN002_LARGE_BLT_H

#include "PrivatePpgtt.h"

namespace n150_copy {
// Internal representation, never an ioctl. The caller must own exclusive,
// pinned, contiguous *device* spans and keep them stable through retirement.
// No firmware, GGTT, panel or active table may be supplied. The builder is
// independent of the two small boot buffers and never activates its image.
struct FrameSpan {
	uint64_t* cpu;
	DmaRange device;
};
struct FramePool {
	FrameSpan tables,source,destination;
};
constexpr unsigned kFramePages=2250; // 1920*1200*4 bytes
constexpr uint64_t kFrameBytes=kFramePages*kGpuPage;
constexpr unsigned kFramePts=(kFramePages+511)/512;
constexpr unsigned kFrameTables=7+2*kFramePts;
constexpr Allocation kFrameSource{0x02000000,kFrameBytes};
constexpr Allocation kFrameDestination{0x03000000,kFrameBytes};
static_assert(kFrameTables==17 && kFrameDestination.va+kFrameBytes<(1ull<<30));
static_assert(kFrameSource.va+kFrameBytes+kGpuPage<kFrameDestination.va);

inline bool frameAddressSpace(FramePool pool,unsigned pat,
	const DmaRange* excluded,unsigned count)
{
	if (!count || count>64 || !excluded || pat>3) return false;
	for (unsigned i=0;i<count;++i) {
		const DmaRange x=excluded[i];
		if (!x.bytes || x.start>=kVaLimit || x.bytes>kVaLimit-x.start) return false;
	}
	const FrameSpan spans[]{pool.tables,pool.source,pool.destination};
	const auto overlap=[](uint64_t a,uint64_t n,uint64_t b,uint64_t m) {
		return a<b+m && b<a+n;
	};
	for (unsigned i=0;i<3;++i) {
		const auto at=reinterpret_cast<uintptr_t>(spans[i].cpu);
		const auto r=spans[i].device;
		if (r.bytes!=(i ? kFrameBytes:kFrameTables*kGpuPage)
			|| !at || (at&4095) || at>UINTPTR_MAX-r.bytes
			|| !validDmaPage(r.start) || r.start>kVaLimit-r.bytes) return false;
		for (unsigned j=0;j<count;++j)
			if (overlap(r.start,r.bytes,excluded[j].start,excluded[j].bytes)) return false;
		for (unsigned j=0;j<i;++j) {
			const auto b=spans[j].device;
			if (overlap(r.start,r.bytes,b.start,b.bytes)
				|| overlap(at,r.bytes,reinterpret_cast<uintptr_t>(spans[j].cpu),b.bytes))
				return false;
		}
	}
	// All checks precede the first write. Page indices 3..6 are a read-only
	// scratch cascade. A partial final PT never exposes the next allocation.
	const auto page=[&](unsigned i){return pool.tables.cpu+i*512;};
	const auto bus=[&](unsigned i){return pool.tables.device.start+i*kGpuPage;};
	const auto link=[&](unsigned i){return bus(i)|3;};
	const auto scratch=leafEntry(bus(6),pat,false);
	fillPage(page(6),0);
	fillPage(page(5),scratch);
	fillPage(page(4),link(5));
	fillPage(page(3),link(4));
	fillPage(page(0),link(3));
	fillPage(page(1),link(4));
	fillPage(page(2),link(5));
	page(0)[0]=link(1);
	page(1)[0]=link(2);
	for (unsigned side=0;side<2;++side) {
		const auto va=side ? kFrameDestination.va:kFrameSource.va;
		const auto address=spans[side+1].device.start;
		for (unsigned j=0;j<kFramePts;++j) {
			const unsigned pt=7+side*kFramePts+j;
			page(2)[(va>>21)+j]=link(pt);
			for (unsigned i=0;i<512;++i) {
				const unsigned n=j*512+i;
				page(pt)[i]=n<kFramePages
					? leafEntry(address+n*kGpuPage,pat,side!=0):scratch;
			}
		}
	}
	return true;
}

// Source is an immutable snapshot, including for overlapping scrolls.
// Coordinates are in pixels. No user pointer or GPU address in the request.
struct FrameRect {
	uint32_t x,y,w,h,fromX,fromY,color;
	BltOperation op;
};
struct FrameList {
	uint32_t version,width,height,count;
	FrameRect rect[kMaxBltBatch];
	// CPU return policy only, never encoded in the ring. A full-image
	// caller needs every byte even for a single small BLT.
	bool regionOutput=false;
};
struct FramePackets {
	uint32_t data[kMaxBltBatch][kPacketDwords];
	unsigned count;
};

inline bool packFrame(const FrameList& list,FramePackets& out)
{
	if (list.version!=1 || !list.count || list.count>kMaxBltBatch
		|| !((list.width==1920 && list.height==1200)
			|| (list.width==1200 && list.height==1920))) return false;
	const uint32_t pitch=list.width*4;
	const auto inside=[&](uint32_t x,uint32_t y,uint32_t w,uint32_t h) {
		return w && h && x<list.width && y<list.height && w<=list.width-x && h<=list.height-y;
	};
	FramePackets packets{};
	for (unsigned i=0;i<list.count;++i) {
		const auto& r=list.rect[i];
		if (!inside(r.x,r.y,r.w,r.h)) return false;
		for (unsigned j=0;j<i;++j) {
			const auto& q=list.rect[j];
			if (q.x<r.x+r.w && r.x<q.x+q.w && q.y<r.y+r.h && r.y<q.y+q.h)
				return false; // split dependent writes at retirement
		}
		const LinearRect dest{kFrameDestination,0,pitch,r.w,r.h};
		auto* p=packets.data[i];
		if (r.op==BltOperation::Fill) {
			if (r.fromX || r.fromY || !packLinearColor(dest,r.color,p,kPacketDwords))
				return false;
		} else if (r.op==BltOperation::Copy) {
			if (r.color || !inside(r.fromX,r.fromY,r.w,r.h)
				|| !packLinearCopy({kFrameSource,0,pitch,r.w,r.h},dest,p,kPacketDwords))
				return false;
			p[6]=(r.fromY<<16)|r.fromX;
		} else return false;
		// Keep both bases aligned even for single-pixel scrolling.
		// Coordinate convention in IGT lib/intel_batchbuffer.c,
		// igt_blitter_fast_copy, factory-14162.B, lines 1018..1025.
		p[2]=(r.y<<16)|r.x;
		p[3]=((r.y+r.h)<<16)|(r.x+r.w);
	}
	packets.count=list.count;
	out=packets;
	return true;
}
}
#endif
