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

static void rcsVertices(uint32_t* dst,unsigned variant)
{
	static constexpr uint32_t corners[4][2] = {{0xbf400000, 0xbf400000},
		{0x3f400000, 0xbf400000}, {0x3f400000, 0x3f400000}, {0xbf400000, 0x3f400000}};
	for (unsigned i = 0; i < 3; i++) {
		const unsigned c = (i + variant) & 3;
		dst[i * 4] = corners[c][0]; dst[i * 4 + 1] = corners[c][1];
		dst[i * 4 + 2] = 0x3f000000; dst[i * 4 + 3] = 0x3f800000;
	}
}

bool matchesRcsVertices(const uint32_t (&words)[12],unsigned variant)
{
	if (variant>3) return false;
	uint32_t expected[12];
	rcsVertices(expected,variant);
	for (unsigned i=0;i<12;++i)
		if (words[i]!=expected[i]) return false;
	return true;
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
	rcsVertices(dst[3],variant);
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

static bool proofBatch(uint32_t* gpuBatch,uint32_t sequence,uint32_t nonce,bool verify)
{
	using namespace NativeGpu::RcsDrawData;
	constexpr size_t words = sizeof(Batch)/sizeof(Batch[0]);
	constexpr uint32_t pipe = UINT32_C(0x7a000004), flags = UINT32_C(0x00101020);
	constexpr uint32_t end = UINT32_C(0x05000000);
	// Keep the generated Mesa baseline unchanged. In the native proof
	// image only, precede the sole L3ALLOC LRI with MI_NOOP per i915
	// v6.6 intel_gpu_commands.h. Do not patch a different preamble.
	constexpr size_t lri = 7;
	static_assert(words == 323 && Batch[lri-1] == 0x69040300
		&& Batch[lri] == 0x11000001 && Batch[lri+1] == 0x0000b134
		&& Batch[lri+2] == 0xb0000040);
	// The pinned baseline ends in a CS stall + RT/data-cache flush.
	// Refuse to silently patch a different generated tail.
	static_assert(Batch[words-7] == pipe && Batch[words-6] == flags
		&& Batch[words-5] == 0 && Batch[words-4] == 0 && Batch[words-3] == 0
		&& Batch[words-2] == 0 && Batch[words-1] == end);
	constexpr uint32_t privateProofVa = uint32_t(kRcsBase + 7*kGpuPage);
	// i915 v6.6 intel_gpu_commands.h: QW_WRITE=1<<14. Preserve the
	// generated stall and flush bits; clear the global-GTT bit.
	constexpr uint32_t writeImmediate = UINT32_C(1) << 14;
	const uint32_t withReceipt[]{pipe,flags | writeImmediate,privateProofVa+8,0,nonce,~nonce,
		pipe,flags | writeImmediate,privateProofVa,0,sequence,~sequence,end};
	constexpr size_t post = words - 7 + 1; // account for the inserted NOOP
	constexpr size_t total = post + sizeof(withReceipt)/sizeof(withReceipt[0]);
	static_assert(total <= kGpuPage/4);
	for (size_t i=0;i<kGpuPage/4;++i) {
		const uint32_t expected = i<lri ? Batch[i] : i==lri ? 0
			: i<post ? Batch[i-1] : i<total ? withReceipt[i-post] : 0;
		if (!verify) gpuBatch[i]=expected;
		else if (gpuBatch[i]!=expected) return false;
	}
	return true;
}

bool stageRcsProof(const DmaPage (&pages)[kRcsVmPages],unsigned pat,unsigned variant,
	const DmaRange* excluded,size_t count,uint32_t sequence,uint32_t nonce)
{
	if (!sequence || sequence == UINT32_MAX || !nonce || nonce == UINT32_MAX
		|| !stageMappedRcs(pages,pat,variant,excluded,count)) return false;
	if (!proofBatch(reinterpret_cast<uint32_t*>(pages[kRcsBatchPage].cpu),
		sequence,nonce,false)) return false;
	auto* proof = reinterpret_cast<uint32_t*>(pages[kRcsReceiptPage].cpu);
	proof[0]=proof[1]=proof[2]=proof[3]=0;
	return true;
}

bool validateRcsFixedImage(const DmaPage (&p)[kRcsVmPages],unsigned pat,
	unsigned variant,uint32_t sequence,uint32_t nonce)
{
	if (pat>3 || variant>3 || !sequence || sequence==UINT32_MAX
		|| !nonce || nonce==UINT32_MAX) return false;
	for (unsigned i=0;i<kRcsVmPages;++i) {
		const auto at=reinterpret_cast<uintptr_t>(p[i].cpu);
		if (!at || (at&4095) || at>UINTPTR_MAX-4095 || !validDmaPage(p[i].dma)) return false;
		for (unsigned j=0;j<i;++j)
			if (p[i].cpu==p[j].cpu || p[i].dma==p[j].dma) return false;
	}
	// Check the complete private tree, including every hole and scratch
	// level. Following only the eight intended VAs could miss an extra alias.
	const auto link=[&](unsigned i) { return p[i].dma|3; };
	const auto scratch=leafEntry(p[7].dma,pat,false);
	for (unsigned i=0;i<512;++i) {
		const auto leaf=i<kRcsPages ? leafEntry(p[kRcsBatchPage+i].dma,pat,i>=6) : scratch;
		if (p[0].cpu[i]!=link(i ? 4 : 1) || p[1].cpu[i]!=link(i ? 5 : 2)
			|| p[2].cpu[i]!=link(i==(kRcsBase>>21) ? 3 : 6) || p[3].cpu[i]!=leaf
			|| p[4].cpu[i]!=link(5) || p[5].cpu[i]!=link(6)
			|| p[6].cpu[i]!=scratch || p[7].cpu[i]) return false;
	}
	using namespace NativeGpu::RcsDrawData;
	const auto resource=[&](unsigned i) {
		return reinterpret_cast<uint32_t*>(p[kRcsBatchPage+i].cpu);
	};
	const auto matches=[&](unsigned i,const auto& src) {
		const auto* data=resource(i);
		for (unsigned j=0;j<kGpuPage/4;++j)
			if (data[j]!=(j<sizeof(src)/sizeof(src[0]) ? src[j] : 0)) return false;
		return true;
	};
	uint32_t vertices[12];
	rcsVertices(vertices,variant);
	if (!proofBatch(resource(0),sequence,nonce,true) || !matches(1,Dynamic)
		|| !matches(2,Surface) || !matches(3,vertices)
		|| !matches(4,Vs) || !matches(5,Fs)) return false;
	return true;
}

bool validateRcsProofImage(const DmaPage (&p)[kRcsVmPages],unsigned pat,
	unsigned variant,uint32_t sequence,uint32_t nonce)
{
	if (!validateRcsFixedImage(p,pat,variant,sequence,nonce)) return false;
	const auto* pixels=reinterpret_cast<const uint32_t*>(p[kRcsTargetPage].cpu);
	const auto* receipt=reinterpret_cast<const uint32_t*>(p[kRcsReceiptPage].cpu);
	for (unsigned i=0;i<kGpuPage/4;++i)
		if (pixels[i]!=kRcsPoison || receipt[i]) return false;
	return true;
}

RcsCheck checkRcsProof(const uint32_t* target,const volatile uint32_t* receipt,
	unsigned variant,uint32_t sequence,uint32_t nonce,bool retired,bool cpuVisible)
{
	if (!target || !receipt || !sequence || sequence == UINT32_MAX
		|| !nonce || nonce == UINT32_MAX || variant > 3) return RcsCheck::BadInput;
	// Do not dereference either mapping before independent retirement and
	// visibility evidence. A valid marker by itself is not a GPU fence.
	if (!retired || !cpuVisible) return RcsCheck::Pending;
	const uint32_t seq = receipt[0], inverse = receipt[1], value = receipt[2], complement = receipt[3];
	if (seq != sequence || inverse != ~sequence) return RcsCheck::Pending;
	return checkRcsPixels(target,1024,variant,nonce,{sequence,seq,value,complement,true,true});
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
