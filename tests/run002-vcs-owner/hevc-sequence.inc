// SPDX-License-Identifier: MIT
// No hardware. The queue, retirement checks and byte comparisons are real.
// The test alone supplies model VD0 events and synthetic Tile Y surfaces.
#include "../../experiments/run002/hevc/NativeHevcProbe.h"
#define N150_DESKTOP_LIVE_PORTS
#include "NativeMediaIssuer.h"
#undef N150_DESKTOP_LIVE_PORTS
namespace hcpSequence {
using namespace sequence;
static unsigned frame;
static bool high;
static NativeVcsBacking::HcpBudget budget{};
static void fillSurface()
{
	assert(model.signaled && model.issued && !model.pinned && frame<3);
	assert(model.g.ring()[25]==0x2804 && model.g.ring()[29]==0x2800);
	// The HCP masks must accept these values. The MFX masks reject both.
	model.status()[0x104/4]=scenario==ChainCabac ? 1:2;
	model.status()[0x108/4]=scenario==ChainDec ? (1u<<18):1;
	HevcStorage s{};
	assert(HevcStorage::plan(128,80,high ? 10:8,6,s));
	auto* out=areas[L::Output].cpu+frame*budget.picture;
	assert(s.surfaceBytes<=budget.picture);
	for (unsigned p=0;p<2;++p) {
		auto* plane=out+(p ? s.pitch*s.uvRows:0);
		for (unsigned y=0;y<(80u>>p);++y) {
			for (unsigned x=0;x<128;++x) {
				const bool red=x/32==frame;
				const unsigned v=p ? (x%2 ? (red ? 240:110):(red ? 90:240)):(red ? 81:41);
				const unsigned byte=x*(high ? 2:1);
				const unsigned off=y/32*s.pitch*32+(byte/16)*512+y%32*16+byte%16;
				plane[off]=high ? 0:v;
				if (high) plane[off+1]=v;
			}
		}
	}
	if (scenario==ChainY || scenario==HcpWrongY) out[15]^=1;
	if (scenario==ChainUv) out[s.pitch*s.uvRows+15]^=1;
	if ((scenario==ChainP010 || scenario==HcpSecondUv) && high) out[s.pitch*s.uvRows+14]^=1;
}
static decltype(peerModel.leave) originalLeave=nullptr;
static bool observe(void* p,uint64_t e)
{
	if (regs[0x550/4]==1 && !model.issued) {
		model.expectedSerial=model.expectedId=++submitted;
		expectedEnters=frame ? 7:8+unsigned(high); // start and prior STOP pin
		model.expectedRoot=root0+frame*budget.tables;
		model.breadcrumb=(frame ? HevcBatch::pWords:HevcBatch::idrWords)-6;
	}
	const bool result=originalLeave(p,e);
	if (!model.attached && model.stopped && model.issued) {
		assert(model.signaled && model.unbinds==1 && !model.pinned);
		const auto time=model.now;
		model={};
		model.now=time;
		++frame;
	}
	return result;
}
static NativeMediaIssuer issuer;
#ifdef N150_DESKTOP_TILE_FILE
#include "vp9-sequence.inc"
#endif
static void publish(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain)
{
	assert(owner.turns==3 && submitted==19 && chain.last()==19 && !owner.paused());
#ifdef N150_DESKTOP_TILE_FILE
	if (scenario>=Vp9Publish) assert(NativeVcsBacking::planHcp(1920,1088,budget));
	else
#endif
	assert(NativeVcsBacking::planHcp(128,80,budget));
	const auto time=model.now;
	model={};
	model.now=time;
	fillVideo=fillSurface;
	originalLeave=peerModel.leave;
	peerModel.leave=observe;
	constexpr uint64_t pub=0x4567;
	constexpr uint32_t avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
	const auto file=picture::serial;
	const auto worker=file+2;
	NativeHcpQualification q;
	MediaReference board{};
	auto table=NativeMediaIssuer::table<issuer>();
	assert(issuer.qualify({pub,avc,0},{0x46d48086,0x80391e50,0,avc,avc,avc,avc,avc,avc}));
	assert(table.info.ops(B_MODULE_INIT)==B_OK && table.reference(pub,board));
	assert(issuer.delegate(pub,18,epoch,worker,avc,1920,1088) && issuer.revoke(worker));
	const auto attempt=[&](){return issuer.publishHcp(board,q,chain,epoch,file,worker);};
	assert(!attempt() && issuer.owns(board) && !q.pending() && !q.blocked());
	for (unsigned depth=0;depth<2;++depth) {
		high=depth;
		frame=0;
		const auto mode=high ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
		const uint64_t before=13+depth;
		const auto run=[&](uint32_t profile){
			return q.run(owner,chain,pub,epoch,file,before,profile,
				[](void*){return peerModel.clockUs(peerModel.cookie);},
				[](void*,unsigned us){peerModel.pauseUs(peerModel.cookie,us);});
		};
		assert(run(high ? RENKU_HEVC_MAIN:RENKU_HEVC_MAIN10)==B_NOT_ALLOWED);
		owner.expected=submitted+((scenario==HcpWrongY || (scenario==HcpSecondUv && high)) ? 1:3);
		owner.decline=scenario==HcpNoPause;
		owner.fail=scenario==HcpReturn;
		owner.invalid=scenario==HcpBadBoard || (scenario==HcpFirstSkip && high);
		const auto rc=run(mode);
		assert(!attempt() && issuer.owns(board) && board.profiles==avc);
		if (owner.decline || owner.invalid) {
			assert(rc==B_NOT_SUPPORTED && !q.uncertain() && !q.pending() && !owner.paused());
			assert(!frame && submitted==19u+depth*3 && chain.ready(epoch) && !references);
			const auto snapshot=[&](){return q.coldRefusal(owner,epoch,rc,mode,chain.last());};
			assert(!snapshot());
			owner.invalid=0; // the existing board is available again, no second probe
			const bool cold=scenario==HcpBadBoard;
			assert(snapshot()==cold && q.blocked()!=cold && !q.pending());
			assert(!q.coldRefusal(owner,epoch,B_BUSY,mode,chain.last())
				&& !q.coldRefusal(owner,epoch,rc,mode,chain.last()+1)
				&& !q.coldRefusal(owner,epoch,rc,RENKU_HEVC_MAIN10,chain.last())
				&& !q.coldRefusal(owner,epoch+1,rc,mode,chain.last()));
			assert(chain.ready(epoch) && chain.last()==submitted && issuer.owns(board));
			printf("PASS Hcp unstarted depth=%u stopped=%u cold=%u no new profile\n",
				depth,submitted,unsigned(cold));
			return;
		}
		assert(q.blocked() && run(mode)==B_NOT_ALLOWED);
		if (owner.fail) {
			assert(rc==B_BUSY && q.uncertain() && owner.paused() && !q.pending());
			puts("PASS HCP failed BCS handoff retains instance, no publication");
			return;
		}
		assert(!q.uncertain() && !owner.paused() && !references);
		if (scenario==HcpWrongY || (scenario==HcpSecondUv && high)) {
			assert(rc==B_BAD_DATA && !q.pending() && !chain.ready(epoch) && frame==1);
			puts("PASS HCP corrupt depth rejected, no publication");
			return;
		}
		assert(rc==B_OK && q.pending() && frame==3 && q.current()==unsigned(mode)
			&& q.last()==submitted && submitted==22+depth*3 && chain.last()==submitted);
		if (scenario==HcpWrongResume) {
			assert(!q.resume(owner,chain,pub,epoch,file,before+2) && !q.pending());
			assert(!q.resume(owner,chain,pub,epoch,file,before+1) && !attempt() && q.blocked());
			puts("PASS HCP skipped BCS completion never authorizes second depth");
			return;
		}
		assert(q.resume(owner,chain,pub,epoch,file,before+1) && !q.pending() && q.blocked());
		if (!high) assert(!attempt() && issuer.owns(board) && board.profiles==avc);
	}
	assert(!issuer.publishHcp(board,q,chain,epoch,file+1,worker));
	assert(!issuer.publishHcp(board,q,chain,epoch,file,worker+1));
	assert(attempt() && !attempt() && issuer.owns(board) && !q.blocked());
	assert(board.profiles==1560 && !issuer.delegate(pub,18,epoch,worker+1,RENKU_VP9_0,1920,1088));
#ifdef N150_DESKTOP_TILE_FILE
	if (scenario>=Vp9Publish) return publishVp9(owner,chain,board,q,pub,file,worker);
#endif
	assert(issuer.delegate(pub,18,epoch,worker+1,RENKU_HEVC_MAIN,3840,2160) && issuer.revoke(worker+1));
	assert(issuer.delegate(pub,18,epoch,worker+2,RENKU_HEVC_MAIN10,3840,2160) && issuer.revoke(worker+2));
	assert(table.info.ops(B_MODULE_UNINIT)==B_OK);
	puts("PASS AVC 3-11-19, HCP 22-25 publication, exact BCS resumes, model only, VCS=NOT_RUN");
}
static void test(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain)
{
	assert(NativeVcsBacking::planHcp(128,80,budget));
	fillVideo=fillSurface;
	for (unsigned depth=0;depth<2;++depth) {
		high=depth;
		const unsigned profile=high ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
		using P=NativeHcpPolicy;
		for (unsigned fault=1;fault<=9;++fault) {
			owner.invalid=fault;
			assert(!P::eligible(owner,epoch,profile,false));
		}
		owner.invalid=0;
		assert(!P::eligible(owner,epoch,profile,true) && !P::eligible(owner,epoch+1,profile,false));
		assert(!P::eligible(owner,epoch,RENKU_AV1_MAIN,false));
		assert(!P::eligible(owner,epoch,RENKU_HEVC_MAIN|RENKU_VP9_0,false));
		assert(P::eligible(owner,epoch,profile,false) && !P::retained(owner,epoch,profile,false));
		auto l=peerModel;
		l.vd0=owner.pausePeer(epoch,2);
		assert(!P::eligible(owner,epoch,profile,false) && P::retained(owner,epoch,profile,false));
		assert(!P::retained(owner,epoch,profile,true) && !P::retained(owner,epoch+1,profile,false));
		l.prediction=true;
		l.continuation=&chain;
		const uint32_t file=picture::serial+3+depth;
		VcsParkReturn proof{};
		NativeHevcProbe untrusted(epoch,file,profile,{});
		assert(untrusted.start(storage,l)==B_NOT_ALLOWED && untrusted.close(proof)==B_OK
			&& !references && !proof.epoch && chain.ready(epoch));
		NativeHevcDesktop::Policy guard{&owner,[](void* p,uint64_t e,uint32_t requested,bool wa){
			return scenario!=ChainPolicy && requested==(high ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN)
				&& P::retained(*static_cast<CandidateEngineOwner*>(p),e,requested,wa);
		},false};
		NativeHevcProbe probe(epoch,file,profile,guard);
		const auto rc=probe.start(storage,l);
		if (scenario==ChainPolicy) {
			assert(rc==B_NOT_ALLOWED && probe.close(proof)==B_OK && !proof.epoch);
			assert(chain.ready(epoch) && !references && !model.attached);
			puts("PASS independent HCP policy required after AVC, no LOAD");
			return;
		}
		assert(rc==B_OK && references==1 && !chain.ready(epoch));
		assert(!gN150VideoEngine.generation(&gN150RenderService));
		for (frame=0;frame<3;++frame) {
			const auto time=model.now;
			model={};
			model.now=time;
			model.expectedSerial=model.expectedId=++submitted;
			model.expectedRoot=root0+frame*budget.tables;
			model.breadcrumb=(frame ? HevcBatch::pWords:HevcBatch::idrWords)-6;
			assert(!chain.expects(submitted+1) && chain.expects(submitted));
			assert(!chain.visible(submitted) && !chain.visibleHcp(&owner,epoch,submitted));
			const auto step=probe.step();
			assert(model.issued && model.stopped && !model.attached && !model.pinned);
			assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
			if (scenario!=ChainHcp && (scenario!=ChainP010 || high)) {
				assert(step!=B_OK && probe.frames()==frame && probe.step()==B_NOT_ALLOWED);
				assert(probe.yErrors()==unsigned(scenario==ChainY));
				assert(probe.uvErrors()==unsigned(scenario==ChainUv || scenario==ChainP010));
				assert(probe.close(proof)==B_OK && proof.newer(owner.previous) && !references);
				assert(!probe.acknowledge(proof) && !chain.ready(epoch) && !chain.returned(proof));
				printf("PASS HCP fault=%u STOP retained without next profile GPU=NOT_RUN\n",scenario);
				return;
			}
			assert(step==B_OK && probe.frames()==frame+1 && !probe.yErrors() && !probe.uvErrors());
		}
		assert(probe.step()==B_NOT_ALLOWED && probe.close(proof)==B_OK);
		assert(!references && proof.newer(owner.previous) && !probe.acknowledge(owner.previous));
		assert(owner.resumePeer(epoch,2,&proof) && probe.acknowledge(proof));
		assert(!probe.acknowledge(proof) && chain.ready(epoch) && chain.last()==submitted);
	}
	// A later AVC worker must continue the same service serial after HCP.
	auto l=peerModel;
	l.vd0=owner.pausePeer(epoch,2);
	l.prediction=true;
	l.continuation=&chain;
	NativeVcsPark next;
	assert(next.start(storage,l)==B_OK && references==1);
	fillVideo=sequence::fill;
	uint32_t n=0,y=0,uv=0;
	assert(runVcsPrediction(epoch,picture::serial+5,n,y,uv)==B_OK && n==3 && !y && !uv);
	VcsParkReturn last{};
	assert(next.stop()==B_OK && !references && next.receipt(last) && last.newer(owner.previous));
	assert(owner.resumePeer(epoch,2,&last) && chain.returned(last));
	assert(chain.last()==18 && submitted==18 && owner.turns==6);
	puts("PASS VD0 AVC to HEVC Main to Main10 to AVC, 18 model LOADs, CSB/CABAC/DEC, STOP, Y+UV, VCS=NOT_RUN");
}
}
