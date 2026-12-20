// SPDX-License-Identifier: MIT
#include "NativeCopyController.h"
#include "NativeCache.h"
#include "NativeCachePolicy.h"

namespace n150_copy {
NativeCopyController::NativeCopyController(DmaSession dma,NativeGpuMmio& mmio,NativeCachePolicy& cache,
	KernelBcsContextProfile profile,NativeCopyAuthority authority)
	: fDma(dma),fMmio(mmio),fCache(cache),fStage(mmio,profile),fAuthority(authority),fQueue(makePlatform(this))
{
}
JobPlatform NativeCopyController::makePlatform(NativeCopyController* self)
{
	return {self,inspect,self->fDma.mapping,self->fMmio.broker(),stage,restore,observe,drained,
		[](void* c,const PinnedCopyMemory& mem,bool beforeGpu) {
			auto& owner=*static_cast<NativeCopyController*>(c);
			const auto dma=owner.fDma.mapping;
			if (!dma.stillUsable(dma.cookie) || mem.mapped!=kPageCount+kGlobalPages)
				return false;
			const bool ok=beforeGpu
				? syncPinnedCpuPages(mem.global,kGlobalPages)
					&& syncPinnedCpuPages(mem.privatePages,kPageCount)
				: syncPinnedCpuPages(mem.global+1,2)
					&& syncPinnedCpuPages(mem.privatePages+kSourcePage,kBacking/kGpuPage)
					&& syncPinnedCpuPages(mem.privatePages+kDestinationPage,kBacking/kGpuPage);
			return ok && dma.stillUsable(dma.cookie);
		},[](void* c,uint64_t epoch) {
			auto& owner=*static_cast<NativeCopyController*>(c);
			// One full scanout walk at retirement, not every poll. Check
			// live MMIO after the walk so a late fault cannot retire.
			return owner.fAuthority.scanoutUnchanged(owner.fAuthority.cookie,epoch)
				&& owner.fMmio.markRetired();
		}};
}
Preflight NativeCopyController::inspect(void* c,JobProof& p)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	if (!d.fAuthority.inspect) return Preflight::NoOwner;
	const auto result=d.fAuthority.inspect(d.fAuthority.cookie,p);
	if (result!=Preflight::Ready) return result;
	if (!d.fAuthority.scanoutUnchanged)
		return Preflight::RetirementUnverified;
	// The driver cannot insert address restrictions from a report/user
	// transaction. Use only the independently retained DMA epoch.
	p.memoryPolicy=d.fDma.policy(p.lease.cookie);
	if (!validCopyMemoryPolicy(p.memoryPolicy)) return Preflight::DmaOwnershipUnverified;
	if (!d.fCache.privatePat(p.lease.cookie,p.pat)) return Preflight::PowerCacheUnverified;
	p.nativeColorFill=p.nativeColorFill && d.fStage.colorBltVerified();
	p.clear=nullptr;
	p.clearCount=0;
	const size_t count=p.allowed.bytes/4096;
	if (!d.fMmio.discover(p.lease.cookie,p.allowed,d.fClear,count))
		return Preflight::GgttUnverified;
	p.clear=d.fClear;
	p.clearCount=count;
	return Preflight::Ready;
}
bool NativeCopyController::stage(void* c,const JobProof& p,const GgttPlan& x,
	const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	const auto dma=d.fDma.mapping;
	if (!dma.stillUsable(dma.cookie) || !d.fMmio.prepareEngine()
		|| !dma.stillUsable(dma.cookie) || !d.fStage.stage(p,x,global,root,tails))
		return false;
	return d.fMmio.bindEngine();
}
bool NativeCopyController::restore(void* c)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	// Retain the GGTT and DMA on an uncertain HWSP restore, including after
	// a partially completed bind when LOAD has never been attempted.
	return d.fMmio.detachEngine() && d.fStage.restore();
}
Retirement NativeCopyController::observe(void* c,const JobProof&,const GgttPlan&,
	const BcsLifetime::Ticket&)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	BcsDeviceState hw{};
	switch (d.fMmio.observeEngine(hw)) {
		case BcsMmioObservation::Unavailable: return {};
		case BcsMmioObservation::Changing:
			// Active queue changes are normal. Nothing can be retired
			// until the idle sample stabilizes and actual CSB is checked.
			return {true,false,false,true,true,false,false};
		case BcsMmioObservation::Stable:
			break;
	}
	if (!hw.noFault()) return {true,false,false,false,true,false,false};
	const bool idle=hw.execlistsIdle();
	// The native idle gate permits reading a retirement receipt. CopyJob
	// still requires actual CSB, ordered breadcrumb, WB invalidate and
	// all pixels before it ever calls markRetired().
	return {true,idle,idle,true,true,idle,idle};
}
bool NativeCopyController::drained(void*,uint64_t)
{
	return false; // no hardware tag reuse in the candidate profile
}
}
