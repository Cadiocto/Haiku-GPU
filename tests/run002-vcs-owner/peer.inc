// SPDX-License-Identifier: MIT
// Test the real NativePeerSession entry and its entire kernel AVC path.
// Only the outer BCS interval and UC hardware are modelled here. The
// native outer lease is exercised separately by run002-tl18/peer.cpp.
static n150_media::VcsParkLease peerModel;
static int64_t system_time() { return peerModel.clockUs(peerModel.cookie); }
static void snooze(unsigned us) { peerModel.pauseUs(peerModel.cookie,us); }
namespace n150_copy {
class CandidateEngineOwner {
public:
	bool busy=false,fail=false;
	unsigned turns=0;
	n150_media::VcsParkReturn previous{};
	bool paused() const { return busy; }
	void* peerDomain() { return &storage; }
	bool peerHeld(uint64_t e,unsigned i) { return busy && i==2 && peerModel.held(peerModel.cookie,e); }
	bool pinPeer(uint64_t e,unsigned i) { return peerHeld(e,i) && peerModel.enter(peerModel.cookie,e); }
	bool unpinPeer(uint64_t e,unsigned i) { return peerHeld(e,i) && peerModel.leave(peerModel.cookie,e); }
	n150_media::NativeVcsBacking* video(uint64_t e) { return peerHeld(e,2) ? &storage:nullptr; }
	volatile uint32_t* pausePeer(uint64_t e,unsigned i)
	{
		assert(e==epoch && i==2 && !busy && !model.pinned && !model.attached);
		if (turns) {
			auto* old=regs;
			regs=vd0Pages[turns%2];
			memcpy(regs,old,4096);
			memset(old,0xff,4096);
		}
		busy=true;
		return regs;
	}
	bool resumePeer(uint64_t e,unsigned i,const n150_media::VcsParkReturn* proof=nullptr)
	{
		assert(peerHeld(e,i) && proof && proof->valid(e));
		assert(!turns || proof->newer(previous));
		assert(proof->id==(turns+1)*3 && proof->serial==proof->id);
		assert(!model.pinned && !model.attached && storage.releasable());
		assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
		assert(!gN150VideoEngine.generation(&gN150RenderService));
		if (fail) return false;
		previous=*proof;
		++turns;
		busy=false;
		return true;
	}
};
}
#define RENKU_RUN002_CANDIDATE_ENGINE_OWNER_H
#define N150_DESKTOP_VCS
#include "NativePeerSession.h"
static void runVcsPeer(bool fail)
{
	peerModel=cold();
	n150_copy::CandidateEngineOwner owner{};
	n150_copy::NativePeerSession peer;
	const auto id=picture::serial;
	bool skipped=false;
	assert(peer.video(owner,epoch,id,0,true,skipped)==B_OK);
	assert(!skipped && !owner.paused() && owner.turns==1 && references==1);
	assert(peer.video(owner,epoch,id,0,true,skipped)==B_NOT_ALLOWED);
	assert(peer.video(owner,epoch,id+1,1,true,skipped)==B_NOT_ALLOWED);
	assert(peer.video(owner,epoch+1,id,1,true,skipped)==B_NOT_ALLOWED);
	assert(peer.video(owner,epoch,id,1,false,skipped)==B_NOT_ALLOWED);
	assert(!skipped && !owner.paused() && owner.turns==1 && sequence::submitted==3);
	owner.fail=fail;
	assert(peer.video(owner,epoch,id,1,true,skipped)==(fail ? B_BUSY:B_OK));
	assert(!skipped && sequence::submitted==6 && !gN150VideoEngine.generation(&gN150RenderService));
	if (fail) {
		assert(owner.paused() && owner.turns==1 && peer.closeVideo(owner)==B_BUSY);
		assert(peer.video(owner,epoch,id,2,true,skipped)==B_NOT_ALLOWED && references==1);
		puts("PASS failed BCS handoff retains suspended provider, no third issue");
		return;
	}
	assert(!owner.paused() && owner.turns==2 && peer.closeVideo(owner)==B_OK);
	assert(!references && peer.video(owner,epoch,id,2,true,skipped)==B_NOT_ALLOWED);
	puts("PASS NativePeerSession two IP turns, one intervening BCS completion, no stale caller");
}

#include "hevc-sequence.inc"
static void runVcsChain(unsigned scenario)
{
	using namespace sequence;
	peerModel=cold();
	n150_copy::CandidateEngineOwner owner{};
	n150_copy::NativePeerSession peer;
	VcsContinuation chain;
	bool skipped=false;
	owner.fail=scenario==FailHandoff;
	assert(peer.video(owner,epoch,picture::serial,0,true,skipped,&chain)
		==(owner.fail ? B_BUSY:B_OK));
	assert(!skipped && submitted==3 && !references && !model.attached && !model.pinned);
	assert(!gN150VideoEngine.generation(&gN150RenderService));
	assert(!chain.ready(epoch+1) && chain.ready(epoch)==!owner.fail);
	if (owner.fail) {
		assert(owner.paused() && !owner.turns);
		puts("PASS failed bootstrap BCS handoff never admits successor");
		return;
	}
	assert(peer.verifiedVideo(owner,epoch,chain,gates::sVcsGrant));
	auto bad=gates::sVcsGrant;
	bad.release=nullptr;
	assert(!peer.verifiedVideo(owner,epoch,chain,bad));
	assert(!peer.verifiedVideo(owner,epoch+1,chain,gates::sVcsGrant));
	assert(!chain.returned(owner.previous));
	for (unsigned i=1;i<=2;++i) {
		auto l=peerModel;
		l.vd0=owner.pausePeer(epoch,2);
		l.prediction=true;
		l.continuation=&chain;
		VcsContinuation wrong;
		auto unrelated=l;
		unrelated.continuation=&wrong;
		NativeVcsPark stale;
		assert(stale.start(storage,unrelated)==B_NOT_ALLOWED && stale.stop()==B_OK && !references);
		NativeVcsPark next;
		if (scenario==Drift) {
			regs[0x34/4]^=8;
			assert(next.start(storage,l)==B_NOT_ALLOWED && !references && submitted==3);
			assert(!model.pinned && !model.attached && !gates::vcs::grant.ticket.serial);
			puts("PASS changed STOP prevents new VCS file attachment");
			return;
		}
		assert(next.start(storage,l)==B_OK && references==1 && !chain.ready(epoch));
		assert(next.initialStop() && !chain.returned(owner.previous));
		VcsParkReturn proof{};
		if (scenario==ChainNoLoad) {
			assert(next.stop()==B_OK && !next.receipt(proof));
			assert(!chain.ready(epoch) && !chain.returned(owner.previous));
			NativeVcsPark reuse;
			assert(reuse.start(storage,l)==B_NOT_ALLOWED && !references && submitted==3);
			puts("PASS idle new file cannot replay predecessor STOP or issue twice");
			return;
		}
		uint32_t n=0,y=0,uv=0;
		const auto status=runVcsPrediction(epoch,picture::serial+i,n,y,uv);
		if (scenario==ChainLostWait || scenario==ChainMfxError) {
			assert(status!=B_OK && n==1 && submitted==5);
			assert(next.stop()==B_OK && next.receipt(proof) && proof.newer(owner.previous));
			assert(proof.serial==5 && !chain.returned(proof) && !chain.ready(epoch) && !references);
			NativeVcsPark again;
			assert(again.start(storage,l)==B_NOT_ALLOWED && !references);
			puts("PASS forced drain after lost WAIT or MFX error cannot authorize another file");
			return;
		}
		assert(status==B_OK && n==3 && !y && !uv);
		assert(next.stop()==B_OK && next.receipt(proof) && proof.newer(owner.previous));
		assert(!references && !chain.ready(epoch) && !chain.returned(owner.previous));
		assert(owner.resumePeer(epoch,2,&proof) && chain.returned(proof));
		assert(chain.ready(epoch) && !chain.returned(proof));
		assert(!peer.verifiedVideo(owner,epoch,chain,gates::sVcsGrant));
	}
	assert(owner.turns==3 && submitted==9 && chain.last()==9);
	if (scenario>=ChainHcp) return hcpSequence::test(owner,chain);
	puts("PASS VCS fixed IP to two independent files, 9 model LOADs, two remaps, exact GGTT return GPU=NOT_RUN");
}
