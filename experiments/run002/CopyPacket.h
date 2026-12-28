// SPDX-License-Identifier: MIT
// Packet layout adapted from chevydan6/renkuos-native-alder-lake-n
// experimental/gen12/LinearCopy.h at 9fc9d65eaf65a80269180189d299a726644b8571.
// Copyright (c) 2026 chevydan6
// Copyright © 2003-2018, 2019 Intel Corporation
// See LICENSE.reference, LICENSE.intel. Hardware reference: i915's
// i915_gem_client_blt.c::prepare_blit and intel_gpu_commands.h.
#ifndef RENKU_N150_COPY_PACKET_H
#define RENKU_N150_COPY_PACKET_H

#include "CopyCheck.h"

namespace n150_copy {
struct Allocation {
	uint64_t va;
	uint64_t bytes;
};

constexpr uint64_t kGpuPage = 4096;
constexpr uint64_t kVaLimit = UINT64_C(1) << 39; // Conservative envelope.
constexpr size_t kPacketDwords = 10;
constexpr uint64_t kBacking = 2 * kGpuPage;
static_assert(kStorage > kGpuPage && kStorage <= kBacking);

inline bool validAllocation(Allocation a)
{
	return a.va && (a.va & (kGpuPage - 1)) == 0 && a.va < kVaLimit
		&& a.bytes == kBacking && a.bytes <= kVaLimit - a.va;
}

struct LinearRect {
	Allocation bo;               // private native PPGTT only, never scanout
	uint64_t offset;             // beginning of the clipped rectangle in bo
	uint32_t pitch,width,height; // bytes per row, pixel width, rows
};

constexpr uint32_t kBltRequestVersion = 1;
enum class BltOperation : uint32_t { Fill = 1, Copy = 2 };
enum class BltFormat : uint32_t { XRGB8888 = 1 };

// Fixed operation contract. Handles are resolved to private kernel allocations;
// no user VA, GPU VA, DMA address or pointer is carried in this request.
struct BltRequest {
	uint32_t version, operation, format, width, height;
	uint32_t sourcePitch, destinationPitch, sourceOffset, destinationOffset;
	uint32_t sourceBytes, destinationBytes, color, reserved;
};
static_assert(sizeof(BltRequest) == 52, "BltRequest ABI v1");

inline bool validBltRect(uint32_t offset,uint32_t pitch,uint32_t width,
	uint32_t height,uint32_t bytes)
{
	if (bytes != kBacking || (offset & 31) || !pitch || pitch > bytes || (pitch & 3)
		|| pitch > 32764 || !width || width > 512 || !height || height > 512
		|| uint64_t(width) * 4 > pitch || offset >= bytes)
		return false;
	const uint64_t span=uint64_t(height-1)*pitch+uint64_t(width)*4;
	return span <= uint64_t(bytes-offset);
}

inline bool validBltRequest(const BltRequest& r)
{
	if (r.version!=kBltRequestVersion || r.format!=uint32_t(BltFormat::XRGB8888)
		|| r.reserved || r.destinationBytes!=kBacking
		|| !validBltRect(r.destinationOffset,r.destinationPitch,r.width,
			r.height,r.destinationBytes))
		return false;
	if (r.operation==uint32_t(BltOperation::Fill))
		return r.sourcePitch==0 && r.sourceOffset==0 && r.sourceBytes==0;
	if (r.operation==uint32_t(BltOperation::Copy))
		return r.sourceBytes==kBacking
			&& validBltRect(r.sourceOffset,r.sourcePitch,r.width,r.height,r.sourceBytes);
	return false;
}
// All jobs use one immutable source (if needed) and one destination.
// No caller-supplied GPU addresses or commands cross the ABI.
constexpr unsigned kMaxBltBatch=16;
struct BltBatch {
	uint32_t count;
	BltRequest jobs[kMaxBltBatch];
};
inline bool needsSource(const BltRequest& r)
{
	return r.operation==uint32_t(BltOperation::Copy);
}
inline bool needsSource(const BltBatch& b)
{
	if (b.count>kMaxBltBatch) return false;
	for (unsigned i=0;i<b.count;++i)
		if (needsSource(b.jobs[i])) return true;
	return false;
}
inline bool validBltRequest(const BltBatch& b)
{
	if (b.count<2 || b.count>kMaxBltBatch) return false;
	for (unsigned i=0;i<b.count;++i) {
		const auto& a=b.jobs[i];
		const auto pitch=a.destinationPitch;
		if (!validBltRequest(a) || pitch!=b.jobs[0].destinationPitch
			|| a.destinationOffset%pitch+a.width*4>pitch
			|| (needsSource(a) && a.sourceOffset%a.sourcePitch+a.width*4>a.sourcePitch))
			return false;
		// Disjoint writes make every BLT independently verifiable.
		const auto x=a.destinationOffset%pitch,y=a.destinationOffset/pitch;
		for (unsigned j=0;j<i;++j) {
			const auto& r=b.jobs[j];
			const auto u=r.destinationOffset%pitch,v=r.destinationOffset/pitch;
			if (x<u+r.width*4 && u<x+a.width*4 && y<v+r.height && v<y+a.height)
				return false;
		}
	}
	return true;
}

inline bool linearRect(LinearRect r)
{
	// A deliberately narrow linear 32-bpp profile. The native VM must
	// already provide non-aliasing immutable/pinned backing for both BOs.
	if (!r.bo.va || (r.bo.va&4095) || r.bo.va>=kVaLimit || !r.bo.bytes
		|| (r.bo.bytes&4095) || r.bo.bytes>kVaLimit-r.bo.va
		|| (r.offset&31) || r.offset>=r.bo.bytes || (r.pitch&3)
		|| r.pitch>32764 || !r.width || r.width>4096 || !r.height || r.height>4096
		|| uint64_t(r.width)*4>r.pitch) return false;
	const uint64_t span=uint64_t(r.height-1)*r.pitch+uint64_t(r.width)*4;
	return span<=r.bo.bytes-r.offset;
}

// Private non-overlapping source/destination only; never use for in-place
// scroll or user batches. Both the VM and this range check are mandatory.
inline bool packLinearCopy(LinearRect s,LinearRect d,uint32_t* words,size_t count)
{
	if (!words || count<kPacketDwords || !linearRect(s) || !linearRect(d)
		|| s.width!=d.width || s.height!=d.height
		|| (s.bo.va<d.bo.va+d.bo.bytes && d.bo.va<s.bo.va+s.bo.bytes))
		return false;
	const auto src=s.bo.va+s.offset,dst=d.bo.va+d.offset;
	const uint32_t packet[kPacketDwords]{
		0x50800008u,(3u<<24)|d.pitch,0,(d.height<<16)|d.width,
		uint32_t(dst),uint32_t(dst>>32),0,s.pitch,uint32_t(src),uint32_t(src>>32)};
	for (unsigned i=0;i<kPacketDwords;++i) words[i]=packet[i];
	return true;
}

inline bool packLinearColor(LinearRect d,uint32_t color,uint32_t* words,size_t count)
{
	if (!words || count<kPacketDwords || !linearRect(d)) return false;
	const auto address=d.bo.va+d.offset;
	const uint32_t packet[kPacketDwords]{
		(2u<<29)|(0x50u<<22)|(3u<<20)|5u,
		(3u<<24)|(0xf0u<<16)|d.pitch,0,(d.height<<16)|d.width,
		uint32_t(address),uint32_t(address>>32),color,0,0,0};
	for (unsigned i=0;i<kPacketDwords;++i) words[i]=packet[i];
	return true;
}
// Fixed 32-bit 1024x1 linear fast BLT of the 4 KiB payload. Guard bytes
// reside outside the rectangle. Called only with kernel-owned private
// PPGTT allocations after *physical* disjointness and residency are proven.
// This encodes one packet, not a standalone executable GPU batch. It does
// not configure CCTL, context/ring, flush, publish, or guarantee retirement.
inline bool packCopy(Allocation src, Allocation dst, uint32_t* words, size_t count)
{
	if (!validAllocation(src) || !validAllocation(dst)) return false;
	return packLinearCopy({src,kGuard,kPayload,kPayload/4,1},
		{dst,kGuard,kPayload,kPayload/4,1},words,count);
}
// Gen12.0 Xe-LP: XY_COLOR_BLT, not the >=12.50 XY_FAST_COLOR_BLT.
// See Linux v6.6 intel_migrate.c emit_clear, Intel MIT command references.
// The destination is only the private PPGTT payload, never GGTT/scanout.
inline bool packColor(Allocation dst,uint32_t color,uint32_t* words,size_t count)
{
	return validAllocation(dst)
		&& packLinearColor({dst,kGuard,kPayload,kPayload/4,1},color,words,count);
}
} // namespace n150_copy
#endif
