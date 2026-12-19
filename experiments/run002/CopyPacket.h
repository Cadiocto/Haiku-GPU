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

// Fixed 32-bit 1024x1 linear fast BLT of the 4 KiB payload. Guard bytes
// reside outside the rectangle. Called only with kernel-owned private
// PPGTT allocations after *physical* disjointness and residency are proven.
// This encodes one packet, not a standalone executable GPU batch. It does
// not configure CCTL, context/ring, flush, publish, or guarantee retirement.
inline bool packCopy(Allocation src, Allocation dst, uint32_t* words, size_t count)
{
	if (!words || count < kPacketDwords || !validAllocation(src)
		|| !validAllocation(dst) || (src.va < dst.va + dst.bytes
			&& dst.va < src.va + src.bytes))
		return false;
	const uint64_t s = src.va + kGuard;
	const uint64_t d = dst.va + kGuard;
	const uint32_t packet[kPacketDwords] = {
		0x50800008u,
		(3u << 24) | uint32_t(kPayload),
		0,
		(1u << 16) | uint32_t(kPayload / 4),
		uint32_t(d), uint32_t(d >> 32),
		0,
		uint32_t(kPayload),
		uint32_t(s), uint32_t(s >> 32)
	};
	for (size_t i = 0; i < kPacketDwords; ++i)
		words[i] = packet[i];
	return true;
}
// Gen12.0 Xe-LP: XY_COLOR_BLT, not the >=12.50 XY_FAST_COLOR_BLT.
// See Linux v6.6 intel_migrate.c emit_clear, Intel MIT command references.
// The destination is only the private PPGTT payload, never GGTT/scanout.
inline bool packColor(Allocation dst,uint32_t color,uint32_t* words,size_t count)
{
	if (!words || count<kPacketDwords || !validAllocation(dst)) return false;
	const uint64_t address=dst.va+kGuard;
	const uint32_t packet[kPacketDwords]{
		(2u<<29)|(0x50u<<22)|(3u<<20)|5u,
		(3u<<24)|(0xf0u<<16)|uint32_t(kPayload),
		0,(1u<<16)|uint32_t(kPayload/4),uint32_t(address),uint32_t(address>>32),color,0,0,0};
	for (unsigned i=0;i<kPacketDwords;++i) words[i]=packet[i];
	return true;
}
} // namespace n150_copy
#endif
