// SPDX-License-Identifier: MIT
// VM, kernel queue and gate are the real ones. Only ELSQ, CSB, HCP
// status and surface writes are simulated. No hardware acceleration.
#include "NativeHevcDesktop.h"
#include <vector>
namespace desktopHcp {
using D=NativeHevcDesktop;
using A=HevcAddresses;
NativeVcsBacking::Pool plan{};
NativeVtdImage vtd;
static uint8_t arena[1<<20];
HevcHcp* parser=nullptr;
D* owner=nullptr;
uint64_t root0;
unsigned submitted,slot;
VideoTag tag{};
const uint8_t* tiles;
size_t bytes;
const char* faultName=nullptr;
bool revoked=false,finished=false;
bool test(const char* x) { return faultName && !strcmp(faultName,x); }
VcsParkLease original;
void faults(VcsParkLease& l)
{
	original=l;
	l.enter=[](void* p,uint64_t e){
		if (!original.enter(p,e)) return false;
		if (model.enters!=7) return true;
		// Isolate a change after the four ELSQ words but before LOAD.
		assert(!model.issued && model.attached && regs[0x510/4] && regs[0x514/4]);
		if (test("root")) model.g.cpu[3*1024+0x33]^=4096;
		if (test("ring")) model.g.ring()[25]=0x800;
		if (test("pin")) pool::changed=areas[L::Mv].cpu;
		if (test("pte")) areas[L::Tables].cpu[0]^=2;
		if (test("batch")) areas[L::Batch].cpu[0]^=1;
		if (test("tail")) areas[L::Batch].cpu[4095]^=1;
		if (test("dummy")) {
			auto* w=reinterpret_cast<uint32_t*>(areas[L::Batch].cpu);
			constexpr auto ref=HevcBatch::idrWords-18-3-3-2-5-1;
			assert(w[ref]==0x73920010 && !w[ref+2]);
			w[ref+2]=1;
		}
		if (test("nal")) areas[L::Nal].cpu[0]^=1;
		if (test("stamp")) areas[L::Stamp].cpu[0]^=1;
		if (test("policy")) revoked=true;
		return true;
	};
	l.pauseUs=[](void* p,unsigned us){
		if (regs[0x9c/4]==0x01000100 && !model.issued) {
			assert(model.pinned && model.attached && !model.signaled);
			model.now+=us;
			model.stopped=true;
			regs[0x9c/4]=0x300;
		} else original.pauseUs(p,us);
	};
	l.leave=[](void* p,uint64_t e){
		if (model.attached && model.stopped && !model.issued && !regs[0x80/4]) {
			assert(!regs[0x510/4] && !regs[0x514/4] && !regs[0x550/4]);
			assert(!regs[0x30/4] && !regs[0x34/4] && !regs[0x38/4]);
			model.attached=false;
			++model.unbinds;
		}
		return original.leave(p,e);
	};
}
void checkMapping(const AvcMemory& allocation)
{
	const auto& v=areas[L::Count+1];
	physical_entry first{};
	assert(get_memory_map(v.cpu,4096,&first,1)==B_OK);
	const auto page=[&](uint64_t entry) {
		const auto at=(entry&~UINT64_C(4095))-first.address;
		assert((entry&1) && at<v.bytes);
		return reinterpret_cast<const uint64_t*>(v.cpu+at);
	};
	const auto* root=reinterpret_cast<const uint64_t*>(v.cpu+v.bytes-8192);
	const auto* pdp=page(page(root[0])[32]);
	const auto leaf=[&](uint64_t iova)->uint64_t {
		if (!pdp[iova>>30]) return 0;
		const auto pd=page(pdp[iova>>30])[(iova>>21)&511];
		return pd ? page(pd)[(iova>>12)&511]:0;
	};
	for (unsigned id=0;id<L::Count;++id) {
		const auto base=allocation.object[id].iova;
		const auto& a=areas[id];
		for (unsigned off=0;off<a.bytes;off+=4096) {
			physical_entry info{};
			assert(get_memory_map(a.cpu+off,4096,&info,1)==B_OK);
			assert(leaf(base+off)==info.address+(id>=L::Output ? 3:1));
		}
		assert(!leaf(base-4096) && !leaf(base+a.bytes));
	}
}
void fill()
{
	assert(model.signaled && model.issued && !model.pinned && bytes<=plan.hcp.picture);
	memcpy(areas[L::Output].cpu+slot*plan.hcp.picture,tiles,bytes);
	areas[L::Mv].cpu[slot*plan.hcp.mv]=submitted;
	if (test("conceal")) model.status()[0x108/4]=1u<<18;
}
}
void nativeHcpBind(HevcHcp::Binding x)
{
	using namespace desktopHcp;
	pool::enabled=true;
	const auto aw=VtdAw::Three;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	assert(D::budget(x.width,x.height,x.count,plan));
	start=maps;
	assert(plan.targets==3 && x.count==20);
	if (x.width==3840) {
		auto large=plan;
		large.targets=x.count;
		static NativeVcsBacking rejected;
		assert(rejected.extend(d,maps,0,large)==B_NO_MEMORY && !n && !memcmp(&maps,&start,sizeof(maps)));
		puts("PASS video desktop rejected 20 physical UHD targets before allocation, unchanged parent");
	}
	auto actual=plan;
	if (x.width>=1920) {
		assert(NativeVcsBacking::desktopPlan(true,actual) && actual.targets==20);
		plan.hcp=actual.hcp;
	}
	auto invalid=actual;
	invalid.hcp.scratch-=4096;
	assert(storage.extend(d,maps,0,invalid)==B_BAD_VALUE && !n && !memcmp(&maps,&start,sizeof(maps)));
	assert(storage.extend(d,maps,0,actual)==B_OK);
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
	active=evicted=true;
	AvcMemory memory{};
	L layout{};
	assert(layout.configure(actual.width,actual.height,true));
	assert(storage.borrowPool(epoch,layout,actual.targets,memory)==B_OK);
	root0=memory.object[L::Tables].iova;
	checkMapping(memory);
	assert(storage.giveBack(epoch,retired)==B_OK);
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	bootBytes=sizeof(n150_vcs_grant);
	auto lease=cold();
	lease.prediction=true;
	faultName=getenv("N150_HEVC_FAULT");
	if (faultName) faults(lease);
	x.generation=epoch;
	x.owner=UINT64_C(9)<<32;
	x.context|=UINT64_C(9)<<32;
	parser=new HevcHcp(x,arena,sizeof(arena));
	D::Policy guard{&storage,[](void* p,uint64_t e,uint32_t profile,bool wa){
		return !revoked && p==&storage && e==epoch && (profile==RENKU_HEVC_MAIN10)==wa;
	},x.profile==RENKU_HEVC_MAIN10};
	D denied(*parser,{});
	assert(denied.start(storage,lease)==B_NOT_ALLOWED && !references && !model.issued);
	owner=new D(*parser,guard);
	assert(owner->start(storage,lease)==B_OK && references==1);
	assert(storage.hcp() && !storage.predicting());
	assert(gN150VideoEngine.generation(&gN150RenderService)==0);
	fillVideo=fill;
}
void nativeHcpSubmit(renku_vld_control raw,const uint8_t* source,size_t size)
{
	using namespace desktopHcp;
	if (finished) return;
	raw.in.owner=parser->binding().owner;
	raw.in.context=parser->binding().context;
	assert(parser->stage(raw,epoch,[](void* to,uint64_t from,size_t length){
		memcpy(to,reinterpret_cast<const void*>(from),length);
		return true;
	})==HevcHcp::Result::Staged);
	const auto& f=*parser->front();
	const auto& t=f.ticket;
	tag={t.owner,t.context,t.output.sequence,t.output.target};
	slot=submitted%plan.targets;
	tiles=source;
	bytes=size;
	assert(bytes==f.storage.surfaceBytes && slot<plan.targets);
	assert(!model.attached && !model.pinned && model.enters==model.leaves);
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	const auto time=model.now;
	model={};
	model.now=time;
	model.expectedId=++submitted;
	model.expectedSerial=UINT64_C(0x200000000)+submitted;
	model.expectedRoot=root0+slot*plan.hcp.tables;
	model.breadcrumb=(f.refCount ? HevcBatch::pWords:HevcBatch::idrWords)-6;
	assert(owner->submit(submitted==1 ? 0:model.expectedSerial-1)==B_NOT_ALLOWED);
	if (test("cabac")) model.scenario=QueueModel::Error;
	const auto rc=owner->submit(model.expectedSerial);
	if (faultName && !test("cabac") && !test("conceal") && !test("close")) {
		assert(rc!=B_OK && !model.issued && !regs[0x550/4] && model.enters==7);
		pool::changed=nullptr;
		finished=true;
		return;
	}
	assert(rc==B_OK && model.issued);
	assert(gates::vcs::grant.ticket.serial==submitted+1);
	assert(model.g.ring()[25]==0x2804 && model.g.ring()[29]==0x2800);
	for (unsigned i=0;i<f.refCount;++i) {
		const auto at=(f.references[i].sequence-1)%plan.targets;
		assert(at!=slot && areas[L::Mv].cpu[at*plan.hcp.mv]==f.references[i].sequence);
	}
}
void nativeHcpWait(const uint8_t* reference,size_t size)
{
	using namespace desktopHcp;
	if (finished) return;
	const auto& x=parser->binding();
	const auto ten=x.profile==RENKU_HEVC_MAIN10;
	const unsigned row=x.width*(ten ? 2:1);
	LinearSurface out{size,0,row*x.height,x.width,x.height,row,row,ten};
	std::vector<uint8_t> pixels(size);
	VideoCompletion result{};
	assert(!owner->read(tag,out,pixels.data(),size));
	if (test("close")) {
		assert(owner->close()==B_OK && !parser->front() && !owner->read(tag,out,pixels.data(),size));
		finished=true;
		return;
	}
	assert(owner->wait(tag,0,result)==B_OK && result.result==RENKU_VLD_PENDING);
	assert(owner->wait(tag,250000000,result)==B_OK);
	if (faultName) {
		assert(result.result==RENKU_VLD_RETIRED_ERROR && !parser->front());
		assert(!owner->read(tag,out,pixels.data(),size));
		finished=true;
		return;
	}
	assert(result.result==RENKU_VLD_VISIBLE);
	assert(!model.attached && model.stopped && model.unbinds==1 && !model.pinned);
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	assert(!owner->read(tag,out,areas[L::Output].cpu+((slot+1)%plan.targets)*plan.hcp.picture,size));
	assert(owner->read(tag,out,pixels.data(),size) && !memcmp(pixels.data(),reference,size));
}
void nativeHcpClose()
{
	using namespace desktopHcp;
	VcsParkReturn proof{};
	assert(owner->close()==B_OK && owner->close()==B_OK);
	assert(!model.attached && !model.pinned && model.unbinds==1 && model.stopped);
	assert(!gates::vcs::grant.ticket.serial && !memcmp(table,baseline,sizeof(baseline)));
	if (model.issued) assert(owner->receipt(proof) && proof.valid(epoch));
	else assert(!owner->receipt(proof));
	if (faultName) {
		assert(finished && submitted==1);
		printf("PASS HCP desktop fault=%s loaded=%u VCS=NOT_RUN\n",faultName,model.issued);
	}
	assert(!references && storage.releasable());
	delete owner;
	delete parser;
	finishGate(false);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
	active=false;
	assert(vtd.discard()==B_OK);
	dropped=true;
	assert(storage.discard()==B_OK);
	printf("PASS HCP desktop root, retirement, STOP and GGTT restoration, frames=%u, VCS=NOT_RUN\n",submitted);
}
