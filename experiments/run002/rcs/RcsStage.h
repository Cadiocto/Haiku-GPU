// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_RCS_STAGE_H
#define RENKU_N150_RCS_STAGE_H
#include "../PrivatePpgtt.h"
namespace n150_copy {
constexpr unsigned kRcsPages = 8;
constexpr unsigned kRcsVmPages = 16;
constexpr uint64_t kRcsBase = 0x400000;
constexpr uint32_t kRcsPoison = 0x19537bad, kRcsColor = 0xffff4000;
struct RcsPage { uint32_t* cpu; uint64_t dma; };
enum class RcsCheck { PixelMatch, BadInput, Pending, PixelMismatch };
bool buildRcsPpgtt(const DmaPage (&p)[kRcsVmPages], unsigned pat,
	const DmaRange* excluded, size_t count);
bool stageRcs(const RcsPage (&pages)[kRcsPages], uint64_t base,
	unsigned variant, const DmaRange* excluded, size_t count);
// Use one page set for both the executable resource image and PTEs.
bool stageMappedRcs(const DmaPage (&pages)[kRcsVmPages], unsigned pat,
	unsigned variant, const DmaRange* excluded, size_t count);
// Reads only the optional proof test target, not a framebuffer.
RcsCheck checkRcsPixels(const uint32_t* target, size_t words,
	unsigned variant, uint32_t nonce, const Completion& completion);
}
#endif
