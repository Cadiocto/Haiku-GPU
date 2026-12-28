// SPDX-License-Identifier: MIT
#include "BcsContext.h"

namespace n150_copy {
bool buildBcs0Context(const KernelBcsContextProfile& p,const BcsLease& lease,
	const GgttPlan& plan,uint64_t root,RingTails tails,const DmaPage (&global)[7])
{
	// Any future positive capability record must come from the resident
	// kernel hardware owner. This function never derives it from PCI IDs.
	if (!p.mainGtGen12Lp || !p.indirectBcs0Verified || !p.auxPolicyVerified
		|| p.device!=0x46d4 || p.revision!=0 || lease.vendor!=0x8086
		|| lease.device!=p.device || lease.revision!=p.revision
		|| lease.subsystemVendor!=0x1e50 || lease.subsystemDevice!=0x8039
		|| !lease.cookie || !validDmaPage(root)
		|| !((tails.normal==kNormalWords*4 && tails.workaround==kRingWords*4)
			|| (p.colorBltVerified && tails.normal>kNormalWords*4
				&& tails.normal<=(kNormalWords+(kMaxBltBatch-1)*kPairExtraWords)*4
				&& (tails.normal-kNormalWords*4)%(kPairExtraWords*4)==0
				&& tails.workaround==tails.normal+8))
		|| !ggttSpan(plan.ring) || plan.ring.bytes!=4096 || !plan.ring.offset
		|| !ggttSpan(plan.context) || plan.context.bytes!=16384 || !plan.context.offset
		|| ((plan.ring.offset|plan.context.offset)&4095) || overlaps(plan.ring,plan.context))
		return false;
	for (unsigned i=0;i<7;++i) {
		const auto at=reinterpret_cast<uintptr_t>(global[i].cpu);
		if (!at || (at&4095) || at>UINTPTR_MAX-4095
			|| !validDmaPage(global[i].dma) || global[i].dma==root) return false;
		for (unsigned j=0;j<i;++j)
			if (global[i].cpu==global[j].cpu || global[i].dma==global[j].dma) return false;
	}
	// The seven globals are individually pinned; no assumption of contiguous
	// CPU addresses, only the four consecutive *GGTT slots* of context.
	for (unsigned i=3;i<7;++i) fillPage(global[i].cpu,0);
	auto* regs=reinterpret_cast<uint32_t*>(global[4].cpu);
	constexpr uint32_t first[]{0x244,0x034,0x030,0x038,0x03c,0x168,0x140,0x110,
		0x1c0,0x1c4,0x1c8,0x180,0x2b4};
	constexpr uint32_t second[]{0x3a8,0x28c,0x288,0x284,0x280,0x27c,0x278,0x274,0x270};
	regs[1]=0x11081019;
	for (unsigned i=0;i<13;++i) regs[2+2*i]=0x22000+first[i];
	regs[0x21]=0x11081011;
	for (unsigned i=0;i<9;++i) regs[0x22+2*i]=0x22000+second[i];
	regs[0x34]=0x05000001;
	regs[3]=0x00090009;
	regs[7]=tails.normal;
	regs[9]=uint32_t(plan.ring.offset);
	regs[11]=1;
	regs[0x31]=uint32_t(root>>32);
	regs[0x33]=uint32_t(root);
	regs[0x61]=0x01000000;
	const uint32_t ctx=uint32_t(plan.context.offset), indirect=ctx+8192;
	regs[0x13]=(ctx+12288)|5;
	regs[0x15]=indirect|2;
	regs[0x17]=0x0d<<6;
	auto* wa=reinterpret_cast<uint32_t*>(global[5].cpu);
	// The explicit kernel profile requires the same qualified non-flat CCS
	// restore/invalidate sequence and private mitigation pages.
	const uint32_t indirectCommands[]{
		0x14c80002,0x600,ctx+4096+0x23*4,0,0x150c0001,0x600,0x3a8,
		0x150c0001,0x600,0x3a8,0x14c80002,0x600,ctx+4096+0x75*4,0,
		0x11020001,0x4248,1,0x0e01c003,0,0x4248,0,0};
	static_assert(sizeof(indirectCommands)<=128);
	for (unsigned i=0;i<sizeof(indirectCommands)/4;++i) wa[i]=indirectCommands[i];
	const uint32_t predicate[]{
		0x10400002,indirect+4096-8,0,0,0x05008000,0x00800000,
		0x10400002,indirect+4096-8,0,1,0x05000000};
	for (unsigned i=0;i<sizeof(predicate)/4;++i) wa[512+i]=predicate[i];
	reinterpret_cast<uint32_t*>(global[6].cpu)[0]=0x05000000;
	return true;
}
}
