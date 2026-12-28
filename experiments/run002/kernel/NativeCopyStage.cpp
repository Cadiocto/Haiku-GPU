// SPDX-License-Identifier: MIT
#include "NativeCopyStage.h"
#include "NativeCache.h"
namespace n150_copy {
bool NativeCopyStage::stage(const JobProof& p,const GgttPlan& plan,
		const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails)
	{
		if (!buildBcs0Context(fProfile,p.lease,plan,root,tails,global)
		|| !syncPinnedCpuPages(global,kGlobalPages)) return false;
		uint64_t entries[kGlobalPages]{};
		for (unsigned i=0;i<kGlobalPages;++i) entries[i]=global[i].dma|1;
		return fMmio.reserve(plan,p.scanout,p.occupied,p.occupiedCount,entries)
			==GgttInstall::Installed;
	}
bool NativeCopyStage::rebuild(const JobProof& p,const GgttPlan& plan,
	const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails)
{
	return buildBcs0Context(fProfile,p.lease,plan,root,tails,global)
		&& syncPinnedCpuPages(global,kGlobalPages);
}
bool NativeCopyStage::restore() { return fMmio.restore(); }
} // namespace n150_copy
