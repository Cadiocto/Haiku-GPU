// SPDX-License-Identifier: MIT
// No hardware. The queue, retirement checks and byte comparisons are real.
// The test alone supplies model VD0 events and synthetic Tile Y surfaces.
#include "../../experiments/run002/hevc/NativeHevcProbe.h"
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
	if (scenario==ChainY) out[15]^=1;
	if (scenario==ChainUv) out[s.pitch*s.uvRows+15]^=1;
	if (scenario==ChainP010 && high) out[s.pitch*s.uvRows+14]^=1;
}
static void test(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain)
{
	assert(NativeVcsBacking::planHcp(128,80,budget));
	fillVideo=fillSurface;
	for (unsigned depth=0;depth<2;++depth) {
		high=depth;
		const unsigned profile=high ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
		auto l=peerModel;
		l.vd0=owner.pausePeer(epoch,2);
		l.prediction=true;
		l.continuation=&chain;
		const uint32_t file=picture::serial+3+depth;
		VcsParkReturn proof{};
		NativeHevcProbe untrusted(epoch,file,profile,{});
		assert(untrusted.start(storage,l)==B_NOT_ALLOWED && untrusted.close(proof)==B_OK
			&& !references && !proof.epoch && chain.ready(epoch));
		NativeHevcDesktop::Policy guard{&storage,[](void* p,uint64_t e,uint32_t requested,bool wa){
			return p==&storage && e==epoch && wa==high && scenario!=ChainPolicy
				&& requested==(high ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN);
		},high};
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
