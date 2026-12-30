// SPDX-License-Identifier: MIT
// Full display gate and park, register model and CPU-written pixels.
namespace sequence {
enum Case { Good, Luma, Chroma, CorruptReference, StaleSlot, Error, MissingStamp,
	Head, Tail, Start, Status, Valid, Hws, Cursor, Queue, WrongGeneration,
	WrongReceipt, LostWait, Continue, DriftTurn, Peers, FailedReturn, Chain, Drift, FailHandoff, ChainNoLoad, ChainLostWait, ChainMfxError,
	ChainHcp, ChainCabac, ChainDec, ChainY, ChainUv, ChainP010, ChainPolicy,
	HcpPublish, HcpWrongResume, HcpWrongY, HcpSecondUv, HcpReturn, HcpNoPause, HcpBadBoard, HcpFirstSkip,
#ifdef N150_DESKTOP_TILE_FILE
	Vp9Publish, Vp9Y, Vp9Uv, Vp9Retained, Vp9Cabac, Vp9Dec, Vp9WrongResume, Vp9Return, Vp9BadBoard, Vp9NoPause, Vp9FirstSkip,
#ifdef N150_TILE_OWNER_TEST
	AvpGood, AvpBusy, AvpError, AvpStatusMbz, AvpUnitMbz, AvpY, AvpUv, AvpRetained, AvpNoCdf,
#endif
#endif
	Count };
static VideoEngine api;
static unsigned scenario,submitted,atFrame;
static AvcIdrQueue::Frame first[2];
static AvcMfx cmds[2];
static uint8_t bytes[2][128];
static uint64_t root0;
static L layout{};
void fill()
{
	assert(model.signaled && model.issued && !model.pinned);
	const auto frame=atFrame;
	const auto bytes=layout.bo[L::Output].bytes;
	auto* out=areas[L::Output].cpu+(frame%2)*bytes;
	auto* dst=out;
	for (unsigned p=0;p<2;++p)
		for (unsigned y=0;y<(80u>>p);y+=32)
			for (unsigned x=0;x<128;x+=16)
				for (unsigned j=0;j<32;++j)
					for (unsigned k=0;k<16;++k) {
						const bool red=x>=32*frame && x<32*(frame+1);
						*dst++=p ? (k%2 ? (red ? 240:110):(red ? 90:240)):(red ? 81:41);
					}
	assert(dst==out+bytes);
	if (frame==2 && scenario==Luma) out[15]^=1;
	if (frame==2 && scenario==Chroma) out[128*96+15]^=1;
	if (frame==1 && scenario==CorruptReference) areas[L::Output].cpu[15]^=1;
	if (frame==1 && scenario==MissingStamp) areas[L::Stamp].cpu[0]^=1;
}
// A terminal receipt identifies the stopped ring. It cannot authorize
// a new queue, even with the same epoch, backing, UC page and grant.
void checkTerminal(const VcsParkLease& lease,const VcsParkReturn& proof)
{
	assert(proof.valid(epoch) && lease.prediction && lease.vd0==regs && !references);
	NativeVcsPark next;
	VcsParkReturn blank{};
	uint32_t saved[1024];
	memcpy(saved,regs,sizeof(saved));
	const auto pins=model.enters;
	assert(next.resume(storage,lease,proof)==B_NOT_ALLOWED);
	assert(next.start(storage,lease)==B_NOT_ALLOWED && next.stop()==B_OK);
	assert(model.enters==pins+1 && model.enters==model.leaves && !references);
	assert(!next.receipt(blank) && !blank.epoch && !memcmp(saved,regs,sizeof(saved)));
	assert(storage.releasable() && !model.pinned && !model.attached
		&& !gN150VideoEngine.generation(&gN150RenderService) && !gates::vcs::grant.ticket.serial
		&& !memcmp(table,baseline,sizeof(baseline)));
}
void test(unsigned c)
{
	scenario=c;
	pool::enabled=true;
	const auto aw=VtdAw::Three;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	auto budget=NativeVcsBacking::desktopPool(false);
#ifdef N150_DESKTOP_TILE_FILE
	if (scenario>=Vp9Publish) assert(NativeVcsBacking::planHcp(1920,1088,budget.hcp));
	else
#endif
	if (scenario>=ChainHcp) assert(NativeVcsBacking::planHcp(128,80,budget.hcp));
	assert(storage.extend(d,maps,scenario>=ChainHcp ? 3:0,budget)==B_OK);
	NativeVtdImage vtd;
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
	active=evicted=true;
	AvcMemory memory{};
	assert(layout.configure(128,80,true));
	assert(storage.borrowPool(epoch,layout,3,memory)==B_NOT_SUPPORTED);
	assert(storage.borrowPool(epoch,layout,2,memory)==B_OK);
	root0=memory.object[L::Tables].iova;
	assert(storage.giveBack(epoch,retired)==B_OK);
	api=gN150VideoEngine;
	assert(api.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	NativeVcsPark park;
	bootBytes=sizeof(n150_vcs_grant);
	auto lease=cold();
	lease.prediction=true;
	if (scenario<Peers) assert(park.start(storage,lease)==B_OK && references==1);
	fillVideo=fill;
	gN150VideoEngine.submit=[](uint64_t e,const AvcIdrQueue::Frame& f,const AvcMfx& cmd,
		const uint8_t* nal) {
		assert(!model.attached && !model.pinned && model.enters==model.leaves);
		assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
		if (submitted) assert(model.stopped && model.unbinds==1 && model.signaled);
		const auto at=atFrame=unsigned(f.sequence-1);
		if (submitted<2) {
			assert(at==submitted && f.bytes<=sizeof(bytes[at]));
			first[at]=f;
			cmds[at]=cmd;
			memcpy(bytes[at],nal,f.bytes);
		}
		++submitted;
		assert(f.sequence==at+1 && f.target==(at%2 ? 21u:22u)
			&& f.reference==(at ? (at%2 ? 22u:21u):0u));
		const auto time=model.now;
		model={};
		model.now=time;
		model.expectedSerial=submitted;
		model.expectedId=1+(submitted-1)%2046;
		model.expectedRoot=root0+(at%2)*layout.bo[L::Tables].bytes;
		model.breadcrumb=AvcBatch::slices+(at ? 28:18);
		if ((at==1 && scenario==Error) || (submitted==5 && scenario==ChainMfxError))
			model.scenario=QueueModel::Error;
		const bool drift=at==1 && scenario>=Head && scenario<=Queue;
		if (drift) {
			const unsigned fields[]={0x34,0x30,0x38,0x234,0x3c,0x80,0x3a0,0x51c};
			regs[fields[scenario-Head]/4]^=1;
		}
		const auto rc=api.submit(e,f,cmd,nal);
		if (drift) {
			assert(rc!=B_OK && !model.issued && !model.attached && !regs[0x550/4]);
			assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
		} else assert(rc==B_OK && model.issued && gates::vcs::grant.ticket.serial==submitted+1);
		return rc;
	};
	gN150VideoEngine.view=[](uint64_t e,const VideoTag& t,VideoView& v) ->status_t {
		const auto rc=api.view(e,t,v);
		if (scenario==StaleSlot && t.sequence==1 && submitted==3) {
			assert(rc==B_BAD_VALUE);
			return B_OK;
		}
		return rc;
	};
	gN150VideoEngine.wait=[](uint64_t e,const VideoTag& t,uint64_t ns,VideoCompletion& v) ->status_t {
		assert(ns==250000000);
		if ((scenario==LostWait && submitted==2) || (scenario==ChainLostWait && submitted==5))
			return B_BUSY;
		const auto rc=api.wait(e,t,ns,v);
		if (scenario==WrongReceipt && submitted==2) ++v.tag.sequence;
		return rc;
	};
#ifdef N150_VCS_PEER_TEST
	if (scenario>=Peers) {
		if (scenario>=Chain) runVcsChain(scenario);
		else runVcsPeer(scenario==FailedReturn);
		gN150VideoEngine=api;
#ifdef N150_DESKTOP_TILE_FILE
		if (scenario==Vp9Return) return;
#endif
		if (scenario==FailedReturn || scenario==FailHandoff || scenario==HcpReturn) return; // lost BCS return pins the instance
		assert(!references && api.info.ops(B_MODULE_UNINIT)==B_OK);
		finishGate(false);
		active=false;
		dropped=true;
		assert(vtd.discard()==B_OK && storage.discard()==B_OK);
		return;
	}
#endif
	uint32_t n=0,y=0,uv=0;
	const auto rc=runVcsPrediction(epoch+(scenario==WrongGeneration),picture::serial,n,y,uv);
	if (scenario==Continue || scenario==DriftTurn) {
		assert(rc==B_OK && n==3 && !y && !uv && submitted==3);
		VcsParkReturn previous{},proof{};
		for (unsigned turn=1;turn<=3;++turn) {
			assert(park.suspend(proof)==B_OK && proof.valid(epoch));
			assert(proof.serial==3*turn && proof.id==3*turn && storage.releasable());
			assert(turn==1 || proof.newer(previous));
			assert(!api.generation(&gN150RenderService) && !api.lowDelay(epoch));
			assert(!model.pinned && !model.attached && !gates::vcs::grant.ticket.serial);
			assert(!memcmp(table,baseline,sizeof(baseline)) && references==1);
			auto* old=regs;
			regs=vd0Pages[turn%2];
			memcpy(regs,old,4096);
			memset(old,0xff,4096);
			lease.vd0=regs;
			if (turn==3) break;
			auto foreign=lease;
			foreign.cookie=&previous;
			assert(park.resume(storage,foreign,proof)==B_NOT_ALLOWED);
			foreign=lease;
			foreign.domain=&previous;
			assert(park.resume(storage,foreign,proof)==B_NOT_ALLOWED);
			for (unsigned which=0;which<6;++which) {
				auto stale=proof;
				if (which==0) ++stale.epoch;
				if (which==1) stale.start+=4096;
				if (which==2) ++stale.tail;
				if (which==3) stale.status^=0x8000;
				if (which==4) ++stale.serial;
				if (which==5) ++stale.id;
				assert(park.resume(storage,lease,stale)==B_NOT_ALLOWED);
				assert(!api.generation(&gN150RenderService) && !regs[0x550/4]);
			}
			if (turn>1) assert(park.resume(storage,lease,previous)==B_NOT_ALLOWED);
			if (scenario==DriftTurn) {
				regs[0x34/4]^=8;
				assert(park.resume(storage,lease,proof)==B_BUSY);
				assert(!api.generation(&gN150RenderService) && !regs[0x550/4]);
				assert(submitted==3 && !model.attached && references==1);
				return; // isolated process, unchanged domain left pinned
			}
			assert(park.resume(storage,lease,proof)==B_OK);
			assert(api.generation(&gN150RenderService)==epoch && api.lowDelay(epoch));
			assert(runVcsPrediction(epoch,picture::serial,n,y,uv)==B_OK);
			assert(n==3 && !y && !uv && submitted==3*(turn+1));
			previous=proof;
		}
		gN150VideoEngine=api;
		assert(park.stop()==B_OK && !references && api.info.ops(B_MODULE_UNINIT)==B_OK);
		finishGate(false);
		active=false;
		dropped=true;
		assert(vtd.discard()==B_OK && storage.discard()==B_OK);
		puts("PASS VCS 3x IP, 9 loads simulated, 2 UC remaps, stale serial/tag rejected, suspended detach");
		return;
	}
	gN150VideoEngine=api;
	assert((rc==B_OK)==(scenario==Good));
	if (scenario==Good) assert(n==3 && !y && !uv && submitted==3);
	else if (scenario==WrongGeneration) assert(!n && !submitted);
	else if (scenario==Luma || scenario==Chroma || scenario==StaleSlot) {
		assert(n==2 && submitted==3 && y==unsigned(scenario==Luma) && uv==unsigned(scenario==Chroma));
	} else assert(n==1 && submitted==2);
	if (scenario==MissingStamp) {
		assert(!storage.releasable() && park.stop()==B_BUSY && storage.discard()==B_BUSY);
		assert(gates::vcs::grant.ticket.serial && model.attached);
		return; // isolated process, lost evidence leaves the entire domain pinned
	}
	assert(storage.releasable() && !model.attached && !memcmp(table,baseline,sizeof(baseline)));
	VcsParkReturn proof{};
	const bool drift=scenario>=Head && scenario<=Queue;
	assert(park.stop()==(drift ? B_BUSY:B_OK));
	assert(park.receipt(proof)==(!drift && submitted>0));
	if (scenario==Good) {
		assert(proof.valid(epoch) && proof.id==3 && proof.serial==3);
		checkTerminal(lease,proof);
		VcsParkReturn blank{};
		assert(park.receipt(blank) && blank.same(proof) && !blank.newer(proof));
		puts("PASS terminal VCS receipt cannot restart a fresh owner, unchanged registers and GGTT");
	}
	assert(!references && api.info.ops(B_MODULE_UNINIT)==B_OK);
	if (drift) return; // foreign ring, no release to BCS permitted
	finishGate(false);
	active=false;
	dropped=true;
	assert(vtd.discard()==B_OK && storage.discard()==B_OK);
}
}
