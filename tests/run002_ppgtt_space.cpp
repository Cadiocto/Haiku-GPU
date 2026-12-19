// SPDX-License-Identifier: MIT
#include "../experiments/run002/PpgttAddressSpace.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace n150_copy;
int main()
{
	alignas(4096) static uint64_t table[32][512], buffers[6][512];
	DmaPage t[32];
	for (unsigned i=0;i<32;++i) {
		t[i]={table[i],0x100000+uint64_t(i)*4096};
		table[i][0]=42;
	}
	VmBinding b[6];
	const uint64_t va[]{0x1ff000,0x200000,0x201000,0x3ffff000,0x40200000,kVaLimit-4096};
	for (unsigned i=0;i<6;++i) b[i]={va[i],{buffers[i],0x700000+uint64_t(i)*4096},i%2!=0};
	uint64_t root=777;
	unsigned used=88;
	const DmaRange no{0x300000,4096};
	assert(!buildAddressSpace(t,8,b,6,0,&no,1,root,used));
	assert(root==777 && used==88 && table[0][0]==42 && table[7][0]==42);
	b[5].page=b[4].page;
	assert(!buildAddressSpace(t,32,b,6,0,&no,1,root,used) && table[7][0]==42);
	b[5].page={buffers[5],0x705000};
	assert(buildAddressSpace(t,32,b,6,0,&no,1,root,used) && root==t[0].dma && used==14);
	const auto resolve=[&](uint64_t addr) {
		unsigned page=0;
		for (unsigned level:{39U,30U,21U}) {
			const auto next=table[page][(addr>>level)&511]&~uint64_t(4095);
			assert(next>=t[0].dma && next<t[0].dma+32*4096);
			page=(next-t[0].dma)/4096;
		}
		return table[page][(addr>>12)&511];
	};
	for (unsigned i=0;i<6;++i)
		assert(resolve(b[i].va)==(b[i].page.dma|1|(i%2 ? 2 : 0)));
	assert(resolve(0x30200000)==(t[7].dma|1)); // read-only hole across unused PDE
	assert(resolve(0x400000000)==(t[7].dma|1)); // read-only hole across unused PDP
	assert(buffers[5][0]==0);
	puts("PASS: native-format multi-PD/PT PPGTT, guard holes, disjoint BOs, exhaustion and high VA boundaries");
}
