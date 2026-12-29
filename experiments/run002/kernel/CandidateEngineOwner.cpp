// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "CandidateEngineOwner.h"
#ifdef N150_DESKTOP_SESSION
#include "CandidatePlatformContract.h"
#endif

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
JobStatus CandidateEngineOwner::prepare(uint64_t client,Pattern p) {
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.prepare(client,p);
}
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const BltRequest& request,
	const void* source,void* destination)
{
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.prepareBlt(client,request,source,destination);
}
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const BltBatch& request,
	const void* source,void* destination)
{
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.prepareBlt(client,request,source,destination);
}
#ifdef N150_DESKTOP_SESSION
JobStatus CandidateEngineOwner::prepareBlt(uint64_t client,const FrameList& request,
	const void* source,void* destination)
{
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.prepareBlt(client,request,source,destination);
}
#endif
JobStatus CandidateEngineOwner::submit(uint64_t client,uint64_t deadline,uint64_t clockFloor)
{
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.submit(client,deadline,clockFloor);
}
JobStatus CandidateEngineOwner::poll(Check& c,const uint64_t* entryClock)
{
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.poll(c,entryClock);
}
JobStatus CandidateEngineOwner::cancel(uint64_t client) {
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return JobStatus::Busy;
#endif
	return fSession.cancel(client);
}
int32_t CandidateEngineOwner::close() {
#ifdef N150_DESKTOP_SESSION
	if (fPeer) return B_BUSY;
#endif
	return fSession.stop();
}
}
#ifdef N150_DESKTOP_SESSION
namespace n150_copy {
volatile uint32_t* CandidateEngineOwner::pausePeer(uint64_t e,unsigned i)
{
	if (fPeer || (i!=1 && i!=2) || !active(e) || !fTranslated.enter(e,false)) return nullptr;
	module_info* m=nullptr;
	if (get_module(RENKU_N150_PEER_CONTROL,&m)!=B_OK) {
		if (!fTranslated.leave(e,false)) fPeer=i;
		return nullptr;
	}
	fControl=reinterpret_cast<n150_peer_control*>(m);
	fPeer=i;
	if (!fControl || !fControl->pause || !fControl->held || !fControl->resume
		|| !fSession.receipt(e,fPause)) return nullptr;
	auto* regs=fControl->pause(e,i,fPause);
	return regs && peerHeld(e,i) ? regs:nullptr;
}
bool CandidateEngineOwner::peerHeld(uint64_t e,unsigned i)
{
	return i && fPeer==i && fControl && fPause.retired.epoch==e && active(e)
		&& fSession.peerPower(e) && fControl->held(e,i);
}
#ifdef N150_DESKTOP_RCS
bool CandidateEngineOwner::renderPower(uint64_t e,RenderPower& out)
{
	return peerHeld(e,1) && fControl->renderPower && fControl->renderPower(e,out);
}
#endif
#ifdef N150_DESKTOP_IRIS
NativeRcsIrisBacking* CandidateEngineOwner::borrowIris(uint64_t e,void* executor,
	bool (*retired)(void*,uint64_t,const rcs_file::Ticket&))
{
	auto& b=fTranslated.fIrisBorrow;
	auto& pages=fTranslated.fFrames.fIris;
	if (!executor || !retired || b.peer || !peerHeld(e,1) || !pages.reserved()
		|| !pages.releasable()) return nullptr;
	b={this,[](void* p,uint64_t epoch) {
		return static_cast<CandidateEngineOwner*>(p)->peerHeld(epoch,1);
	},executor,retired};
	if (fTranslated.irisHeld(e)) return &pages;
	b={};
	return nullptr;
}
bool CandidateEngineOwner::returnIris(uint64_t e,void* executor)
{
	auto& b=fTranslated.fIrisBorrow;
	if (b.peer!=this || b.executor!=executor || !fTranslated.irisHeld(e)
		|| !fTranslated.fFrames.fIris.releasable()) return false;
	b={};
	return true;
}
#endif
bool CandidateEngineOwner::resumePeer(uint64_t e,unsigned i,const n150_media::VcsParkReturn* proof,
	const RcsParkReturn* renderStatus)
{
#ifdef N150_DESKTOP_IRIS
	if (fTranslated.fIrisBorrow.peer || !fTranslated.fFrames.fIris.releasable()) return false;
#endif
#ifdef N150_DESKTOP_VCS
	if (i==2) {
		const auto* storage=video(e);
		if (!storage || !storage->releasable()) return false;
	}
#endif
	if (!peerHeld(e,i) || !fControl->resume(e,i,proof,renderStatus)) return false;
	BcsPause after{};
	if (!fSession.receipt(e,after) || after.hws!=fPause.hws || after.mask!=fPause.mask
		|| after.irq!=fPause.irq || after.cursor!=fPause.cursor
		|| !after.retired.after.same(fPause.retired.after)) return false;
	fControl=nullptr;
	const auto result=put_module(RENKU_N150_PEER_CONTROL);
	if (!fTranslated.leave(e,false) || result!=B_OK || !active(e)) return false;
	fPeer=0;
	fPause={};
	return true;
}
}
#endif
