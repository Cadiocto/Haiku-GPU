// SPDX-License-Identifier: MIT
#include "../experiments/run002/rcs/RcsContext.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
alignas(4096) static uint64_t buffers[kRcsGlobalPages+kRcsVmPages][512];
int main()
{
	DmaPage global[kRcsGlobalPages]{}, vm[kRcsVmPages]{};
	for (unsigned i=0;i<kRcsGlobalPages;++i) global[i]={buffers[i],0x100000+8192*i};
	for (unsigned i=0;i<kRcsVmPages;++i) vm[i]={buffers[kRcsGlobalPages+i],0x200000+4096*i};
	RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const GgttSpan ring{0x10000,4096}, context{0x20000,65536};
	buffers[0][0]=42;
	auto wrong=profile;
	wrong.device=0x46d1;
	assert(!buildRcsContext(wrong,ring,context,kRcsBase,global,vm) && buffers[0][0]==42);
	wrong=profile; wrong.rpcsQualified=false;
	assert(!buildRcsContext(wrong,ring,context,kRcsBase,global,vm) && buffers[0][0]==42);
	const auto prev=vm[15];
	vm[15]=global[16];
	assert(!buildRcsContext(profile,ring,context,kRcsBase,global,vm) && buffers[0][0]==42);
	vm[15]=prev;
	assert(!buildRcsContext(profile,ring,context,kRcsBase+4096,global,vm) && buffers[0][0]==42);
	assert(buildRcsContext(profile,ring,context,kRcsBase,global,vm));
	const auto* cmds=reinterpret_cast<const uint32_t*>(buffers[0]);
	const auto* regs=reinterpret_cast<const uint32_t*>(buffers[2]);
	const auto* wa=reinterpret_cast<const uint32_t*>(buffers[15]);
	assert(cmds[1]==0x18800101 && cmds[2]==kRcsBase && cmds[3]==0 && cmds[5]==0);
	assert(regs[7]==24 && regs[9]==ring.offset && regs[0x43]==profile.rpcs
		&& regs[0x33]==vm[0].dma && regs[0xb9]==0x05000001);
	assert(regs[0x15]==((context.offset+14*4096)|2)
		&& wa[22]==0x4208 && wa[23]==1 && buffers[16][0]==0x05000000);
	puts("PASS: fixed Gen12 RCS context, private batch ring, 46D4 contract, no cross-address or CPU backing alias");
}
