// SPDX-License-Identifier: MIT
// Gen12 4K entry layout and private scratch hierarchy follow the pinned
// Intel i915 and N100 references recorded in RUN-STATE.md.
#ifndef RENKU_N150_PRIVATE_PPGTT_H
#define RENKU_N150_PRIVATE_PPGTT_H

#include "CopyPacket.h"

namespace n150_copy {
constexpr unsigned kPageCount = 12;
constexpr uint64_t kWindow = UINT64_C(0x200000);
constexpr Allocation kCopySource{kWindow + 2 * kGpuPage, kBacking};
constexpr Allocation kCopyDestination{kWindow + 6 * kGpuPage, kBacking};
constexpr unsigned kSourcePage = 8;
constexpr unsigned kDestinationPage = 10;

struct DmaPage {
	uint64_t* cpu;
	uint64_t dma;
};
struct DmaRange {
	uint64_t start;
	uint64_t bytes;
};

inline bool intersectsDmaPage(uint64_t a, DmaRange r)
{
	// Caller validates both bounds first.
	return a < r.start + r.bytes && r.start < a + kGpuPage;
}

inline bool validDmaPage(uint64_t a)
{
	return a != 0 && (a & (kGpuPage - 1)) == 0 && a <= kVaLimit - kGpuPage;
}

inline uint64_t leafEntry(uint64_t dma, unsigned pat, bool writable)
{
	return dma | 1 | (writable ? 2 : 0) | (uint64_t(pat & 1) << 3)
		| (uint64_t(pat & 2) << 3) | (uint64_t(pat & 4) << 5);
}

inline void fillPage(uint64_t* p, uint64_t value)
{
	for (unsigned i = 0; i < 512; i++)
		p[i] = value;
}

struct PteMap {
	unsigned index;
	unsigned backing;
	bool writable;
};

// Real 4-level page-table image into exclusively owned pinned pages. Slots
// 0-3 are active root/PDP/PD/PT, 4-6 scratch cascade, 7 private scratch.
// Any allowlist entries must refer only to separately owned data pages >= 8.
// No PTE stores before all input is checked. Publication and coherency are
// outside this CPU-side API.
template<unsigned N, unsigned M>
inline bool buildPrivateWindow(const DmaPage (&p)[N], uint64_t window,
	const PteMap (&map)[M], unsigned pat, const DmaRange* excluded, size_t count)
{
	static_assert(N >= 9 && N <= 16 && M >= 1 && M <= 8);
	if (!window || window >= (UINT64_C(1) << 30) || (window & ((1u << 21) - 1))
		|| pat > 3 || (!excluded && count) || count > 64)
		return false;
	for (size_t j = 0; j < count; j++) {
		const DmaRange& r = excluded[j];
		if (!r.bytes || r.start >= kVaLimit || r.bytes > kVaLimit - r.start)
			return false;
	}
	for (unsigned i = 0; i < N; i++) {
		const uintptr_t cpu = reinterpret_cast<uintptr_t>(p[i].cpu);
		if (!cpu || (cpu & (kGpuPage - 1)) || cpu > UINTPTR_MAX - (kGpuPage - 1)
			|| !validDmaPage(p[i].dma))
			return false;
		for (unsigned j = 0; j < i; j++)
			if (p[i].cpu == p[j].cpu || p[i].dma == p[j].dma)
				return false;
		for (size_t j = 0; j < count; j++)
			if (intersectsDmaPage(p[i].dma, excluded[j]))
				return false;
	}
	for (unsigned i = 0; i < M; i++) {
		if (map[i].index >= 512 || map[i].backing < 8 || map[i].backing >= N)
			return false;
		for (unsigned j = 0; j < i; j++)
			if (map[i].index == map[j].index || map[i].backing == map[j].backing)
				return false;
	}
	const uint64_t scratch = leafEntry(p[7].dma, pat, false);
	fillPage(p[7].cpu, 0);
	fillPage(p[6].cpu, scratch);
	fillPage(p[5].cpu, p[6].dma | 3);
	fillPage(p[4].cpu, p[5].dma | 3);
	fillPage(p[0].cpu, p[4].dma | 3);
	fillPage(p[1].cpu, p[5].dma | 3);
	fillPage(p[2].cpu, p[6].dma | 3);
	fillPage(p[3].cpu, scratch);
	p[0].cpu[0] = p[1].dma | 3;
	p[1].cpu[0] = p[2].dma | 3;
	p[2].cpu[window >> 21] = p[3].dma | 3;
	for (unsigned i = 0; i < M; i++)
		p[3].cpu[map[i].index] = leafEntry(p[map[i].backing].dma, pat, map[i].writable);
	return true;
}

inline bool buildPrivatePpgtt(const DmaPage (&p)[kPageCount], unsigned pat,
	const DmaRange* excluded, size_t count)
{
	constexpr PteMap map[] = {{2, kSourcePage, false}, {3, kSourcePage + 1, false},
		{6, kDestinationPage, true}, {7, kDestinationPage + 1, true}};
	return buildPrivateWindow(p, kWindow, map, pat, excluded, count);
}
} // namespace n150_copy
#endif
