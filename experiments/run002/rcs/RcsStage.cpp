// SPDX-License-Identifier: MIT
// Layout and test scene based on the N100 reference RcsDrawImage.h at
// 9fc9d65eaf65a80269180189d299a726644b8571 (MIT).
// Copyright (c) 2026 chevydan6
#include "RcsStage.h"
#include "RcsDrawGenerated.h"

namespace n150_copy {
template <size_t N>
static void copyWords(uint32_t* dst, const uint32_t (&src)[N])
{
	static_assert(N <= 1024);
	for (size_t i = 0; i < N; i++) dst[i] = src[i];
}

bool buildRcsPpgtt(const DmaPage (&p)[kRcsVmPages], unsigned pat,
	const DmaRange* excluded, size_t count)
{
	// Batch, dynamic, surface, vertices and shaders cannot be destinations.
	// The output target and private post-sync scratch alone are writable.
	constexpr PteMap map[] = {{0, 8, false}, {1, 9, false}, {2, 10, false},
		{3, 11, false}, {4, 12, false}, {5, 13, false}, {6, 14, true}, {7, 15, true}};
	return buildPrivateWindow(p, kRcsBase, map, pat, excluded, count);
}

bool stageRcs(const RcsPage (&pages)[kRcsPages], uint64_t base,
	unsigned variant, const DmaRange* excluded, size_t count)
{
	if (base != kRcsBase || variant > 3 || (!excluded && count) || count > 64)
		return false;
	for (size_t j = 0; j < count; j++)
		if (!excluded[j].bytes || excluded[j].start >= kVaLimit
			|| excluded[j].bytes > kVaLimit - excluded[j].start) return false;
	for (unsigned i = 0; i < kRcsPages; i++) {
		const auto address = reinterpret_cast<uintptr_t>(pages[i].cpu);
		if (!address || (address & 4095) || address > UINTPTR_MAX - 4095
			|| !validDmaPage(pages[i].dma))
			return false;
		for (unsigned j = 0; j < i; j++)
			if (pages[i].cpu == pages[j].cpu || pages[i].dma == pages[j].dma) return false;
		for (size_t j = 0; j < count; j++)
			if (intersectsDmaPage(pages[i].dma, excluded[j])) return false;
	}

	// Only a generation-exclusive owner may supply pages. Future RCS context/
	// ring/CSB and all page-table backing must also be DMA-disjoint; this
	// stage does not install mappings or publish a batch.
	static constexpr uint32_t corners[4][2] = {{0xbf400000, 0xbf400000},
		{0x3f400000, 0xbf400000}, {0x3f400000, 0x3f400000}, {0xbf400000, 0x3f400000}};
	uint32_t* dst[kRcsPages];
	for (unsigned i = 0; i < kRcsPages; i++) {
		dst[i] = pages[i].cpu;
		for (unsigned j = 0; j < 1024; j++) dst[i][j] = i == 6 ? kRcsPoison : 0;
	}
	using namespace NativeGpu::RcsDrawData;
	copyWords(dst[0], Batch);
	copyWords(dst[1], Dynamic);
	copyWords(dst[2], Surface);
	copyWords(dst[4], Vs);
	copyWords(dst[5], Fs);
	for (unsigned i = 0; i < 3; i++) {
		const unsigned c = (i + variant) & 3;
		dst[3][i * 4] = corners[c][0]; dst[3][i * 4 + 1] = corners[c][1];
		dst[3][i * 4 + 2] = 0x3f000000; dst[3][i * 4 + 3] = 0x3f800000;
	}
	return true;
}

bool stageMappedRcs(const DmaPage (&pages)[kRcsVmPages], unsigned pat,
	unsigned variant, const DmaRange* excluded, size_t count)
{
	if (variant > 3 || !buildRcsPpgtt(pages,pat,excluded,count)) return false;
	RcsPage resource[kRcsPages];
	for (unsigned i = 0; i < kRcsPages; ++i)
		resource[i] = {reinterpret_cast<uint32_t*>(pages[8+i].cpu),pages[8+i].dma};
	return stageRcs(resource,kRcsBase,variant,excluded,count);
}

RcsCheck checkRcsPixels(const uint32_t* target, size_t words, unsigned variant,
	uint32_t nonce, const Completion& c)
{
	if (!target || words != 1024 || variant > 3 || !nonce)
		return RcsCheck::BadInput;
	if (!c.retired || !c.cpuVisible || !c.expectedSequence
		|| c.expectedSequence != c.sequence || nonce != c.nonce || ~nonce != c.complement)
		return RcsCheck::Pending;
	// The emitted viewport scales X and Y by +16 and biases both by 16;
	// linear surface rows increase with window Y. The vertices at +/-0.75
	// land at 4 and 28. Single-sample evaluation is at (x+.5, y+.5).
	// Exactly 24 centers lie on the diagonal; no center lies on the outer
	// edges. Do not prescribe tie-breaking there, but reject other colors.
	for (int y = 0; y < 32; ++y) {
		for (int x = 0; x < 32; ++x) {
			const auto pixel = target[32 * y + x];
			const bool square = x >= 4 && x < 28 && y >= 4 && y < 28;
			const int distances[] = {x - y, x + y - 31, y - x, 31 - x - y};
			const int side = distances[variant];
			if (square && !side) {
				if (pixel != kRcsColor && pixel != kRcsPoison)
					return RcsCheck::PixelMismatch;
			} else if (pixel != (square && side > 0 ? kRcsColor : kRcsPoison))
				return RcsCheck::PixelMismatch;
		}
	}
	return RcsCheck::PixelMatch;
}
}
