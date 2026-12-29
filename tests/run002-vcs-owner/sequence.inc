// SPDX-License-Identifier: MIT
// Full display gate and park, register model and CPU-written pixels.
namespace sequence {
enum Case { Good, Luma, Chroma, CorruptReference, StaleSlot, Error, MissingStamp,
	Head, Tail, Start, Status, Valid, Hws, Cursor, Queue, WrongGeneration,
	WrongReceipt, LostWait, Count };
static VideoEngine api;
static unsigned scenario,submitted;
static uint64_t root0;
static L layout{};
void fill()
{
	assert(model.signaled && model.issued && !model.pinned);
	const auto frame=submitted-1;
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
	assert(storage.extend(d,maps,0,NativeVcsBacking::desktopPool(false))==B_OK);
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
	assert(park.start(storage,lease)==B_OK && references==1);
	fillVideo=fill;
	gN150VideoEngine.submit=[](uint64_t e,const AvcIdrQueue::Frame& f,const AvcMfx& cmd,
		const uint8_t* nal) {
		assert(!model.attached && !model.pinned && model.enters==model.leaves);
		assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
		if (submitted) assert(model.stopped && model.unbinds==1 && model.signaled);
		const auto at=submitted++;
		assert(f.sequence==submitted && f.target==(at%2 ? 21u:22u)
			&& f.reference==(at ? (at%2 ? 22u:21u):0u));
		const auto time=model.now;
		model={};
		model.now=time;
		model.expectedSerial=model.expectedId=submitted;
		model.expectedRoot=root0+(at%2)*layout.bo[L::Tables].bytes;
		model.breadcrumb=AvcBatch::slices+(at ? 28:18);
		if (at==1 && scenario==Error) model.scenario=QueueModel::Error;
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
		if (scenario==LostWait && submitted==2) return B_BUSY;
		const auto rc=api.wait(e,t,ns,v);
		if (scenario==WrongReceipt && submitted==2) ++v.tag.sequence;
		return rc;
	};
	uint32_t n=0,y=0,uv=0;
	const auto rc=runVcsPrediction(epoch+(scenario==WrongGeneration),picture::serial,n,y,uv);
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
	assert(!references && api.info.ops(B_MODULE_UNINIT)==B_OK);
	if (drift) return; // foreign ring, no release to BCS permitted
	finishGate(false);
	active=false;
	dropped=true;
	assert(vtd.discard()==B_OK && storage.discard()==B_OK);
}
}
