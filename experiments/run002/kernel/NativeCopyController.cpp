// SPDX-License-Identifier: MIT
#include "NativeCopyController.h"

namespace n150_copy {
NativeCopyController::NativeCopyController(IdentityDmaOwner& dma,NativeGpuMmio& mmio,
	KernelBcsContextProfile profile,NativeCopyAuthority authority)
	: fDma(dma),fMmio(mmio),fStage(mmio,profile),fAuthority(authority),fQueue(makePlatform(this))
{
}
JobPlatform NativeCopyController::makePlatform(NativeCopyController* self)
{
	return {self,inspect,self->fDma.callbacks(),self->fMmio.broker(),stage,restore,observe,drained};
}
Preflight NativeCopyController::inspect(void* c,JobProof& p)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	if (!d.fAuthority.inspect) return Preflight::NoOwner;
	const auto result=d.fAuthority.inspect(d.fAuthority.cookie,p);
	if (result!=Preflight::Ready) return result;
	if (!d.fAuthority.startEngine || !d.fAuthority.detachEngine)
		return Preflight::BcsContextUnverified;
	if (!d.fAuthority.observe || !d.fAuthority.proveDrained)
		return Preflight::RetirementUnverified;
	// The driver cannot insert address restrictions from a report/user
	// transaction. Use only the independently retained DMA epoch.
	p.memoryPolicy=d.fDma.policy(p.lease.cookie);
	if (!validCopyMemoryPolicy(p.memoryPolicy)) return Preflight::DmaOwnershipUnverified;
	return Preflight::Ready;
}
bool NativeCopyController::stage(void* c,const JobProof& p,const GgttPlan& x,
	const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	if (!d.fStage.stage(p,x,global,root,tails)) return false;
	d.fBound=p;
	d.fPlan=x;
	d.fEngineAttempted=true;
	return d.fAuthority.startEngine(d.fAuthority.cookie,p,x);
}
bool NativeCopyController::restore(void* c)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	// The engine's HWSP pointer must be repointed/detached BEFORE undoing
	// its GGTT mapping, even if LOAD was never issued. A failed initialization
	// has this same rule; do not treat it as an unpublished empty engine.
	if (d.fEngineAttempted) {
		if (!d.fAuthority.detachEngine(d.fAuthority.cookie,d.fBound,d.fPlan)) return false;
		d.fEngineAttempted=false;
	}
	if (!d.fStage.restore()) return false;
	d.fBound={};
	d.fPlan={};
	return true;
}
Retirement NativeCopyController::observe(void* c,const JobProof& proof,const GgttPlan& plan,
	const BcsLifetime::Ticket& ticket)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	return d.fAuthority.observe(d.fAuthority.cookie,proof,plan,ticket);
}
bool NativeCopyController::drained(void* c,uint64_t epoch)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	return d.fAuthority.proveDrained && d.fAuthority.proveDrained(d.fAuthority.cookie,epoch);
}
}
