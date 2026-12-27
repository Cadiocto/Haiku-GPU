// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_RCS_STAGE_H
#define RENKU_N150_RCS_STAGE_H
#include "../PrivatePpgtt.h"
namespace n150_copy {
constexpr unsigned kRcsPages = 8;
constexpr unsigned kRcsVmPages = 16;
constexpr unsigned kRcsBatchPage=8, kRcsTargetPage=14, kRcsReceiptPage=15;
constexpr uint64_t kRcsBase = 0x400000;
constexpr uint32_t kRcsPoison = 0x19537bad, kRcsColor = 0xffff4000;
struct RcsPage { uint32_t* cpu; uint64_t dma; };
enum class RcsCheck { PixelMatch, BadInput, Pending, PixelMismatch };
// Only the four fixed proof triangles can be imported from a BO.
bool matchesRcsVertices(const uint32_t (&words)[12],unsigned variant);
bool buildRcsPpgtt(const DmaPage (&p)[kRcsVmPages], unsigned pat,
	const DmaRange* excluded, size_t count);
bool stageRcs(const RcsPage (&pages)[kRcsPages], uint64_t base,
	unsigned variant, const DmaRange* excluded, size_t count);
// Use one page set for both the executable resource image and PTEs.
bool stageMappedRcs(const DmaPage (&pages)[kRcsVmPages], unsigned pat,
	unsigned variant, const DmaRange* excluded, size_t count);
// A separate variant for a future qualified native RCS job. Insert two
// ordered 64-bit post-sync writes to the private proof page, never GGTT.
bool stageRcsProof(const DmaPage (&pages)[kRcsVmPages],unsigned pat,unsigned variant,
	const DmaRange* excluded,size_t count,uint32_t sequence,uint32_t nonce);
// Check private PPGTT, scratch, commands, shaders and draw state. After
// retirement the two writable pages are checked separately.
bool validateRcsFixedImage(const DmaPage (&pages)[kRcsVmPages],unsigned pat,
	unsigned variant,uint32_t sequence,uint32_t nonce);
// Read-only check of the inactive pinned image. Requires exclusive owner
// custody through arm. Never accepts arbitrary client-supplied commands.
bool validateRcsProofImage(const DmaPage (&pages)[kRcsVmPages],unsigned pat,
	unsigned variant,uint32_t sequence,uint32_t nonce);
RcsCheck checkRcsProof(const uint32_t* target,const volatile uint32_t* receipt,
	unsigned variant,uint32_t sequence,uint32_t nonce,bool retired,bool cpuVisible);
// Reads only the optional proof test target, not a framebuffer.
RcsCheck checkRcsPixels(const uint32_t* target, size_t words,
	unsigned variant, uint32_t nonce, const Completion& completion);
}
#endif
