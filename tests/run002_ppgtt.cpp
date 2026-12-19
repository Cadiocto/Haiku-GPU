// SPDX-License-Identifier: MIT
#include "../experiments/run002/PrivatePpgtt.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace n150_copy;
alignas(4096) static uint64_t mem[kPageCount][512];
int main()
{
	DmaPage p[kPageCount];
	for (unsigned i = 0; i < kPageCount; i++)
		p[i] = {mem[i], 0x300000 + 4096 * i};
	memset(mem, 0x55, sizeof(mem));
	const DmaRange forbidden{p[11].dma + 17, 1};
	assert(!buildPrivatePpgtt(p, 3, &forbidden, 1));
	assert(mem[0][0] == UINT64_C(0x5555555555555555));
	const auto saved = p[11];
	p[11].dma = p[10].dma;
	assert(!buildPrivatePpgtt(p, 3, nullptr, 0));
	p[11] = saved;
	const DmaRange overflow{UINT64_MAX - 100, 101};
	assert(!buildPrivatePpgtt(p, 3, &overflow, 1));
	assert(!buildPrivatePpgtt(p, 8, nullptr, 0));
	assert(buildPrivatePpgtt(p, 3, nullptr, 0));
	assert(mem[0][0] == (p[1].dma | 3) && mem[0][1] == (p[4].dma | 3));
	assert(mem[1][0] == (p[2].dma | 3));
	assert(mem[2][1] == (p[3].dma | 3));
	assert(mem[3][2] == (p[8].dma | 0x19) && mem[3][3] == (p[9].dma | 0x19));
	assert(mem[3][6] == (p[10].dma | 0x1b) && mem[3][7] == (p[11].dma | 0x1b));
	assert(mem[3][4] == (p[7].dma | 0x19));
	assert(mem[7][511] == 0);
	assert(mem[9][0] == UINT64_C(0x5555555555555555));
	puts("PASS: PPGTT image, scratch hierarchy, DMA deny ranges and no write on rejection");
}
