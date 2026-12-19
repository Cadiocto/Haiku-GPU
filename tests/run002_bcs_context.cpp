// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsContext.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	alignas(4096) uint64_t backing[14][512]{};
	DmaPage p[7];
	for (unsigned i=0;i<7;++i) p[i]={backing[i*2],0x100000+i*8192};
	GgttPlan g{{0x4000,4096},{0x5000,4096},{0x6000,4096},{0x7000,16384}};
	const BcsLease lease{0x8086,0x46d4,0x1e50,0x8039,0,73};
	const RingTails tails{152,160};
	auto profile=KernelBcsContextProfile{0x46d4,0,true,true,false};
	backing[8][0]=42;
	assert(!buildBcs0Context(profile,lease,g,0x803000,tails,p) && backing[8][0]==42);
	profile.auxPolicyVerified=true;
	p[6].dma=p[5].dma;
	assert(!buildBcs0Context(profile,lease,g,0x803000,tails,p) && backing[8][0]==42);
	p[6].dma=0x100000+6*8192;
	assert(!buildBcs0Context(profile,lease,g,p[0].dma,tails,p) && backing[8][0]==42);
	assert(buildBcs0Context(profile,lease,g,0x803000,tails,p));
	const auto* regs=reinterpret_cast<uint32_t*>(backing[8]);
	assert(regs[1]==0x11081019 && regs[7]==152 && regs[9]==0x4000
		&& regs[0x13]==0xa005 && regs[0x15]==0x9002 && regs[0x33]==0x803000);
	assert(backing[12][0]==0x05000000 && backing[9][0]==0);
	puts("PASS: fixed BCS0 context image, disjoint noncontiguous CPU pages, qualification gate");
}
