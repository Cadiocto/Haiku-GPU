// SPDX-License-Identifier: MIT
#include "../experiments/run002/rcs/RcsStage.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
alignas(4096) static uint32_t mem[8][1024];
alignas(4096) static uint64_t mappings[kRcsVmPages][512];
int main()
{
	DmaPage vm[kRcsVmPages];
	for (unsigned i = 0; i < kRcsVmPages; i++)
		vm[i] = {mappings[i], 0x800000 + 4096 * i};
	assert(buildRcsPpgtt(vm, 3, nullptr, 0));
	assert(mappings[2][2] == (vm[3].dma | 3));
	for (unsigned i = 0; i < 8; i++)
		assert(mappings[3][i] == (vm[8 + i].dma | (i < 6 ? 0x19 : 0x1b)));
	RcsPage p[kRcsPages];
	for (unsigned i = 0; i < kRcsPages; i++) p[i] = {mem[i], 0x500000 + 4096 * i};
	const DmaRange bad{p[3].dma + 17, 1};
	assert(!stageRcs(p, kRcsBase, 0, &bad, 1) && mem[0][0] == 0);
	p[7].dma = p[6].dma;
	assert(!stageRcs(p, kRcsBase, 0, nullptr, 0) && mem[0][0] == 0);
	p[7].dma = 0x507000;
	const Completion c{22, 22, 393, ~UINT32_C(393), true, true};
	for (unsigned v = 0; v < 4; v++) {
		assert(stageRcs(p, kRcsBase, v, nullptr, 0));
		const auto* batch = p[0].cpu;
		assert(batch[322] == 0x05000000);
		auto* pixels = p[6].cpu;
		assert(checkRcsPixels(pixels, 1024, v, 393, c) == RcsCheck::PixelMismatch);
		const unsigned x = v < 2 ? 20 : 10, y = (v == 0 || v == 3) ? 10 : 20;
		pixels[y * 32 + x] = kRcsColor; // simulated readback fixture only
		assert(checkRcsPixels(pixels, 1024, v, 394, c) == RcsCheck::Pending);
		assert(checkRcsPixels(pixels, 1024, v, 393, c) == RcsCheck::PixelMatch);
	}
	puts("PASS: fixed native RCS resource image and readback gates, not shader execution");
}
