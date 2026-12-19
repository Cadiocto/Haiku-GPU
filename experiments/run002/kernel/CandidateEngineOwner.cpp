// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "CandidateEngineOwner.h"

namespace n150_copy {
CandidateEngineOwner::CandidateEngineOwner(NativeVtdPlatform vtd,NativePowerOwner power,
	NativeHardwareFence fence,KernelBcsContextProfile profile,NativeCopyAuthority platform)
	: fPlatform(platform), fVtd(vtd), fIdentity(fVtd.callbacks()),
	  fSession(fIdentity.callbacks(),power,fence,profile,gatedAuthority(this))
{
}
NativeCopyAuthority CandidateEngineOwner::gatedAuthority(CandidateEngineOwner* self)
{
	return {self,
		[](void* c,JobProof& proof) {
			auto& owner=*static_cast<CandidateEngineOwner*>(c);
			if (!owner.fPlatform.inspect) return Preflight::NoOwner;
			const auto r=owner.fPlatform.inspect(owner.fPlatform.cookie,proof);
			if (r!=Preflight::Ready) return r;
			proof.lease.cookie=owner.fIdentity.token();
			GgttSpan active{};
			if (!owner.fIdentity.scanoutStillHeld(proof.lease.cookie,&active))
				return Preflight::ScanoutUnverified;
			proof.scanout=active; // actual live scanout, never caller supplied
			return Preflight::Ready;
		},
		[](void* c,const JobProof& proof,const GgttPlan& plan,const BcsLifetime::Ticket& ticket) {
			auto& owner=*static_cast<CandidateEngineOwner*>(c);
			if (!owner.fPlatform.observe) return Retirement{};
			auto r=owner.fPlatform.observe(owner.fPlatform.cookie,proof,plan,ticket);
			// A full PTE read is expensive. Check it at retirement, not
			// repeatedly while the engine is still executing. The live
			// DMA/PM lease is already rechecked by the per-access fence.
			if (r.ownerStillHeld && r.switchedAway && r.engineIdle)
				r.scanoutUnchanged=r.scanoutUnchanged
					&& owner.fIdentity.scanoutStillHeld(proof.lease.cookie);
			return r;
		},
		[](void* c,uint64_t generation) {
			auto& owner=*static_cast<CandidateEngineOwner*>(c);
			return owner.fPlatform.proveDrained
				&& owner.fPlatform.proveDrained(owner.fPlatform.cookie,generation);
		}};
}
int32_t CandidateEngineOwner::start(DmaRange regs,GgttSpan allowed,NativeWakeProfile wake)
{
	if (!fPlatform.inspect || !fPlatform.observe || !fPlatform.proveDrained) return B_NOT_ALLOWED;
	return fSession.start(regs,allowed,wake);
}
JobStatus CandidateEngineOwner::prepare(uint64_t client,Pattern p) { return fSession.prepare(client,p); }
JobStatus CandidateEngineOwner::submit(uint64_t client,uint64_t deadline) { return fSession.submit(client,deadline); }
JobStatus CandidateEngineOwner::poll(Check& c) { return fSession.poll(c); }
JobStatus CandidateEngineOwner::cancel(uint64_t client) { return fSession.cancel(client); }
int32_t CandidateEngineOwner::close() { return fSession.stop(); }
}
