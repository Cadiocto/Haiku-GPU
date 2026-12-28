// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "CandidateEngineOwner.h"

namespace n150_copy {
namespace {
DmaSession translatedSession(NativeTranslatedDma& owner)
{
	auto s=dmaSession(owner);
	s.beginReturn=[](void* p,const BcsReturn& r) {
		return static_cast<NativeTranslatedDma*>(p)->beginReturn(r);
	};
	s.returnHeld=[](void* p,uint64_t e) {
		return static_cast<NativeTranslatedDma*>(p)->returnHeld(e);
	};
	return s;
}
}
CandidateEngineOwner::CandidateEngineOwner(NativeVtdPlatform vtd,NativePowerOwner power,
	NativeHardwareFence fence,KernelBcsContextProfile profile,NativeCopyAuthority platform,NativeTranslatedHandoff handoff)
	: fPlatform(platform), fVtd(vtd,handoff.cookie), fIdentity(fVtd.callbacks()),
	  fTranslated(fIdentity,handoff),
	  fSession(translatedSession(fTranslated),power,fence,profile,gatedAuthority(this))
{
	fSession.requireWindowOwner(windowProvider(fPlatform),handoff.original);
	fTranslated.bindPreSwitch(&fSession,[](void* session,uint64_t epoch) {
		return static_cast<NativeCopySession*>(session)->originals(epoch);
	},[](void* session,uint64_t epoch) {
		return static_cast<NativeCopySession*>(session)->releaseReady(epoch);
	},&fSession.legacyEntry());
}
NativeCopyAuthority CandidateEngineOwner::gatedAuthority(CandidateEngineOwner* self)
{
	return {self,
		[](void* c,JobProof& proof) {
			auto& owner=*static_cast<CandidateEngineOwner*>(c);
			if (!owner.fPlatform.inspect) return Preflight::NoOwner;
			const auto r=owner.fPlatform.inspect(owner.fPlatform.cookie,proof);
			if (r!=Preflight::Ready) return r;
			if (!proof.lease.cookie || proof.lease.cookie!=owner.fIdentity.token())
				return Preflight::NoOwner;
			GgttSpan active{};
			if (!owner.fIdentity.scanoutStillHeld(proof.lease.cookie,&active))
				return Preflight::ScanoutUnverified;
			proof.scanout=active; // actual live scanout, never caller supplied
			return Preflight::Ready;
		},
		[](void* c,uint64_t epoch) {
			return static_cast<CandidateEngineOwner*>(c)->fIdentity.scanoutStillHeld(epoch);
		}};
}
int32_t CandidateEngineOwner::start(DmaRange regs,GgttSpan allowed,NativeWakeProfile wake)
{
	if (!fPlatform.inspect) return B_NOT_ALLOWED;
	return fSession.start(regs,allowed,wake);
}
JobStatus CandidateEngineOwner::prepare(uint64_t client,Pattern p) { return fSession.prepare(client,p); }
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const BltRequest& request,
	const void* source,void* destination)
{
	return fSession.prepareBlt(client,request,source,destination);
}
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const BltBatch& request,
	const void* source,void* destination)
{
	return fSession.prepareBlt(client,request,source,destination);
}
#ifdef N150_DESKTOP_SESSION
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const FrameList& request,
	const void* source,void* destination)
{
	return fSession.prepareBlt(client,request,source,destination);
}
#endif
JobStatus CandidateEngineOwner::submit(uint64_t client,uint64_t deadline,uint64_t clockFloor)
{
	return fSession.submit(client,deadline,clockFloor);
}
JobStatus CandidateEngineOwner::poll(Check& c,const uint64_t* entryClock)
{
	return fSession.poll(c,entryClock);
}
JobStatus CandidateEngineOwner::cancel(uint64_t client) { return fSession.cancel(client); }
int32_t CandidateEngineOwner::close() { return fSession.stop(); }
}
