// SPDX-License-Identifier: MIT
// Test the real NativePeerSession entry and its entire kernel AVC path.
// Only the outer BCS interval and UC hardware are modelled here. The
// native outer lease is exercised separately by run002-tl18/peer.cpp.
static n150_media::VcsParkLease peerModel;
static int64_t system_time() { return peerModel.clockUs(peerModel.cookie); }
static void snooze(unsigned us) { peerModel.pauseUs(peerModel.cookie,us); }
#include "EngineTopology46d4.h"
namespace n150_copy {
class CandidateEngineOwner {
public:
	bool busy=false,fail=false;
	unsigned invalid=0,expected=0;
	bool decline=false;
	bool renderIdentity(uint64_t e,uint32_t& pci,uint32_t& subsystem,uint32_t& revision)
	{
		pci=invalid==1 ? 0x46d08086:0x46d48086;
		subsystem=invalid==2 ? 0:0x80391e50;
		revision=invalid==3;
		return e==epoch && invalid!=4;
	}
	bool topology(Topology46d4& t)
	{
		t={epoch+(invalid==5),1,uint8_t(invalid==6 ? 4:invalid==7 ? 3:5),uint8_t(invalid==8 ? 2:1)};
		return invalid!=9;
	}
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
		if (decline) return nullptr;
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
		const auto serial=expected ? expected:(turns+1)*3;
		assert(proof->serial==serial && proof->id==1+(serial-1)%2046
			&& proof->series==(serial-1)/2046);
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
	const bool longRun=scenario==Chain && getenv("N150_VCS_LONG");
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
		if (longRun) {
			// First boundary coincides with a file change. The second
			// falls within a file. No directly seeded queue counters.
			const unsigned last=i==1 ? 2046:4095;
			while (submitted<last)
				assert(runVcsPrediction(epoch,picture::serial+i,n,y,uv)==B_OK && n==3 && !y && !uv);
			assert(submitted==last);
			owner.expected=last;
		}
		if (scenario>=HcpPublish) {
			// Two model worker files with 8 fresh visible AVC loads each.
			// Complete the turn with two shorter bindings (3+3+2).
			assert(runVcsPrediction(epoch,picture::serial+i,n,y,uv)==B_OK && n==3 && !y && !uv);
			const uint64_t file=uint64_t(picture::serial+i)<<32;
			const AvcIdrQueue::Binding b{file|1,file|2,0,128,80,2,{22,21},true};
			assert(api.bind(epoch,b)==B_OK);
			for (unsigned j=0;j<2;++j) {
				auto f=first[j];
				f.owner=b.owner;
				f.context=b.context;
				const VideoTag tag{f.owner,f.context,f.sequence,f.target};
				assert(gN150VideoEngine.submit(epoch,f,cmds[j],bytes[j])==B_OK);
				VideoCompletion result{};
				assert(api.wait(epoch,tag,250000000,result)==B_OK && result.tag.equals(tag)
					&& result.result==RENKU_VLD_VISIBLE);
			}
			assert(api.unbind(epoch,b.owner,b.context)==B_OK);
			owner.expected=3+i*8;
		}
		assert(next.stop()==B_OK && next.receipt(proof) && proof.newer(owner.previous));
		assert(!references && !chain.ready(epoch) && !chain.returned(owner.previous));
		if (longRun) {
			auto stale=proof;
			++stale.series;
			assert(!stale.valid(epoch) && !chain.returned(stale));
			stale=proof;
			stale.serial-=2046;
			assert(!stale.valid(epoch) && !chain.returned(stale));
		}
		assert(owner.resumePeer(epoch,2,&proof) && chain.returned(proof));
		assert(chain.ready(epoch) && !chain.returned(proof));
		assert(!peer.verifiedVideo(owner,epoch,chain,gates::sVcsGrant));
	}
	if (longRun) {
		assert(owner.turns==3 && submitted==4095 && chain.last()==4095);
		puts("PASS VD0 continuation 4095 AVC model jobs, file and in-file tag renewal, GGTT returned GPU=NOT_RUN");
		return;
	}
	if (scenario>=HcpPublish) return hcpSequence::publish(owner,chain);
	assert(owner.turns==3 && submitted==9 && chain.last()==9);
	if (scenario>=ChainHcp) return hcpSequence::test(owner,chain);
	puts("PASS VCS fixed IP to two independent files, 9 model LOADs, two remaps, exact GGTT return GPU=NOT_RUN");
}
