// SPDX-License-Identifier: MIT
#include "../experiments/run002/rcs/RcsStage.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;

alignas(4096) static uint64_t mappings[8][512];
alignas(4096) static uint32_t mem[8][1024];

static void reference(unsigned variant, uint32_t* target)
{
	// Independent directed-edge reference; vertices in doubled window coordinates.
	const int vertices[][2] = {{8,8},{56,8},{56,56},{8,56}};
	for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
		bool inside = true;
		for (unsigned j = 0; j < 3; j++) {
			const auto& a = vertices[(variant+j)%4];
			const auto& b = vertices[(variant+(j+1)%3)%4];
			inside &= (b[0]-a[0])*(2*y+1-a[1]) - (b[1]-a[1])*(2*x+1-a[0]) > 0;
		}
		target[y*32+x] = inside ? kRcsColor : kRcsPoison;
	}
}
int main()
{
	DmaPage vm[kRcsVmPages];
	RcsPage p[kRcsPages];
	for (unsigned i = 0; i < 8; i++) {
		vm[i] = {mappings[i], 0x800000 + 4096 * i};
		p[i] = {mem[i], 0x500000 + 4096 * i};
		vm[8+i] = {reinterpret_cast<uint64_t*>(p[i].cpu), p[i].dma};
	}
	assert(buildRcsPpgtt(vm, 3, nullptr, 0));
	assert(mappings[2][2] == (vm[3].dma | 3));
	for (unsigned i = 0; i < 8; i++)
		assert(mappings[3][i] == (p[i].dma | (i < 6 ? 0x19 : 0x1b)));
	const DmaRange bad{p[3].dma + 17, 1};
	assert(!stageRcs(p, kRcsBase, 0, &bad, 1) && mem[0][0] == 0);
	p[7].dma = p[6].dma;
	assert(!stageRcs(p, kRcsBase, 0, nullptr, 0) && mem[0][0] == 0);
	p[7].dma = vm[15].dma;
	const Completion c{22, 22, 393, ~UINT32_C(393), true, true};
	for (unsigned v = 0; v < 4; v++) {
		assert(stageMappedRcs(vm, 3, v, nullptr, 0));
		assert(p[0].cpu[322] == 0x05000000);
		auto* pixels = p[6].cpu;
		const auto verify = [&](Completion done) {return checkRcsPixels(pixels,1024,v,393,done);};
		assert(verify(c) == RcsCheck::PixelMismatch);
		const unsigned x = v < 2 ? 20 : 10, y = (v == 0 || v == 3) ? 10 : 20;
		pixels[y * 32 + x] = kRcsColor;
		assert(verify(c) == RcsCheck::PixelMismatch);
		reference((v+1)%4,pixels); assert(verify(c) == RcsCheck::PixelMismatch);
		reference(v,pixels); assert(verify(c) == RcsCheck::PixelMatch);
		unsigned diagonal = 0;
		for (unsigned j = 4; j < 28; ++j) {
			const auto i = (v & 1) ? 31 - j : j;
			pixels[32*j+i] = kRcsColor;
			assert(verify(c) == RcsCheck::PixelMatch);
			pixels[32*j+i] = 0xffffffff;
			assert(verify(c) == RcsCheck::PixelMismatch);
			pixels[32*j+i] = kRcsPoison;
			++diagonal;
		}
		assert(diagonal == 24);
		pixels[y*32+x] = kRcsPoison; assert(verify(c) == RcsCheck::PixelMismatch);
		reference(v,pixels); pixels[990] = kRcsColor; assert(verify(c) == RcsCheck::PixelMismatch);
		reference(v,pixels);
		Completion bad = c; bad.sequence--; assert(verify(bad) == RcsCheck::Pending);
		bad = c; bad.retired = false; assert(verify(bad) == RcsCheck::Pending);
		bad = c; bad.cpuVisible = false; assert(verify(bad) == RcsCheck::Pending);
		bad = c; bad.complement ^= 1; assert(verify(bad) == RcsCheck::Pending);
		assert(checkRcsPixels(pixels,1024,v,394,c) == RcsCheck::Pending);
	}
	puts("PASS: RCS all four independent triangles, same mapped backing and completion gates");
}
