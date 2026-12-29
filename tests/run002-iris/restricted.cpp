// SPDX-License-Identifier: MIT
// RAM-only registration and ticket unit test. The host Picture double
// exercises client-copy and refusal handling only, never RCS execution.
#include "NativeRcsFile.h"
#include "NativeRcsRestricted.h"
#include "RcsSceneClient.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
using namespace n150_copy;
using namespace n150_copy::rcs_file;
namespace {
constexpr uint64_t epoch=93;
constexpr uint32_t generation=15;
enum Mode { Normal,NoBegin,Changed,Old,LostEnd,NoRetirement,BadPixel,NoLoad,Mismatch,LostPin } mode;
struct HostPicture {
	RcsSceneKey key{};
	bool consumed=false,finished=false;
	bool retained() const { return finished && mode==LostPin; }
	bool bind(RcsSceneKey k) {
		assert(!key.epoch && k.valid());
		key=k;
		return true;
	}
	RcsParkReturn returned() const {
		if (!finished || mode==NoLoad || mode==LostPin) return {};
		return {key.epoch,0x8001,8,0x300,0,0,1,1};
	}
	bool readback(RcsSceneKey k,uint32_t (&out)[1024]) {
		if (consumed || !finished || !key.same(k) || mode==Old) return false;
		consumed=true;
		for (unsigned i=0;i<1024;++i) {
			const auto x=i%32,y=i/32;
			out[i]=x<28 && y>=4 && x>y ? kRcsColor:kRcsPoison;
		}
		if (mode==BadPixel) out[0]=0;
		return true;
	}
} picture;
rcs_detail::Restricted<HostPicture> q;
NativeRcsIrisBacking backing;
VtdPredecessor old;
VtdMapPlan plan;
bool live,paused;
unsigned draws,ends;
constexpr DmaRange forbidden{0x800000,0x100000};
constexpr AddressRestrictions limits{&forbidden,1,kVaLimit};
const RcsIrisDomain domain{&old,epoch,{0x2000000,20*4096},{0xc00000,0x100000},
	{limits,limits},&old,VtdAw::Three,
	[](void*,uint64_t e){ return e==epoch && !live; },
	[](void*,uint64_t e){ return e==epoch && live && paused; },
	[](void*,uint64_t e){ return e==epoch && !live && !paused; },
	[](void*,uint64_t e,const Ticket& t) {
		return mode!=NoRetirement && q.retired(e,t);
	}};
const RcsRestrictedOwner owner{&old,epoch,generation,
	{128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{}},
	{0,6,{0xfff,0xfff},false},
	[](void*,uint64_t e,uint32_t g){ return e==epoch && g==generation && live; },
	[](void*,const RcsSceneKey& k){
		assert(!paused && k.epoch==epoch && k.generation==generation && k.valid());
		return paused=mode!=NoBegin;
	},
	[](void*,const RcsSceneKey& k)->status_t {
		assert(paused && picture.key.same(k) && !picture.finished);
		picture.finished=true;
		++draws;
		return mode==NoLoad || mode==Mismatch ? B_BAD_DATA:B_OK;
	},
	[](void*,const RcsSceneKey& k,const RcsParkReturn* proof) {
		++ends;
		assert(paused && k.valid());
		if (mode==Changed || mode==NoLoad) assert(!proof);
		else assert(proof && proof->valid(epoch) && picture.key.same(k));
		if (mode==LostEnd) return false;
		paused=false;
		return true;
	}};
void* areas[16]{};
size_t lengths[16]{};
NativeRcsFile* file;
template<class T> status_t run(uint32_t op,T& req) {
	return NativeRcsFile::control(file,q.provider(),31,generation,op,&req,sizeof(req));
}
alignas(4096) uint32_t baseline[8][1024];
}
team_id team_get_current_team_id() { return 31; }
status_t get_area_info(area_id,area_info*) { assert(false); return B_BAD_DATA; }
status_t vm_delete_area(team_id,area_id,bool) { assert(false); return B_BAD_DATA; }
status_t vm_change_clones_to_null_areas(area_id) { assert(false); return B_BAD_DATA; }
area_id vm_clone_area(team_id,const char*,void**,unsigned,unsigned,unsigned,area_id,bool)
	{ assert(false); return B_BAD_DATA; }
area_id create_area(const char*,void** p,unsigned,size_t bytes,unsigned,unsigned)
{
	for (unsigned i=0;i<16;++i) if (!areas[i]) {
		*p=areas[i]=aligned_alloc(4096,bytes);
		assert(*p);
		lengths[i]=bytes;
		return i;
	}
	return B_NO_MEMORY;
}
status_t delete_area(area_id id)
{
	assert(id>=0 && id<16 && areas[id]);
	free(areas[id]);
	areas[id]=nullptr;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(bytes==4096 && count==1);
	for (unsigned i=0;i<3;++i) {
		const auto at=uintptr_t(ptr)-uintptr_t(areas[i]);
		if (!areas[i] || at>=lengths[i]) continue;
		out->address=0x3000000+i*0x10000+at;
		out->size=4096;
		return B_OK;
	}
	return B_BAD_DATA;
}
int main()
{
	RcsPage pages[8]{};
	Binding bindings[8]{};
	for (unsigned i=0;i<8;++i) {
		pages[i]={baseline[i],0x4000000+i*4096};
		bindings[i]={i+1,4096,kRcsBase+i*4096,i>=6,baseline[i]};
	}
	assert(stageRcs(pages,kRcsBase,0,&forbidden,1));
	assert(preserveIdentity(plan,{0x100000,4096}));
	old.count=1;
	old.pages[0].physical=0xb00000;
	assert(backing.reserve(domain,plan,8,6,2,3)==B_OK);
	live=true;
	auto unsafe=owner;
	unsafe.hardware.contextIsolation=true;
	assert(!q.setup(unsafe,backing,picture) && !q.provider());
	// A fixed drawing probe must never invent DSS masks or a clock
	// when firmware did not provide sufficient hardware information.
	const auto unknown=fork();
	assert(unknown>=0);
	if (!unknown) {
		auto absent=owner;
		absent.hardware={};
		assert(q.setup(absent,backing,picture) && q.provider()->fixedSceneOnly);
		Topology topology{};
		Item item{1,sizeof(topology),0,uintptr_t(&topology)};
		Items query{1,0,uintptr_t(&item)};
		assert(run(QueryI915,query)==B_NOT_SUPPORTED && !topology.slices && !topology.subMask);
		item.size=0;
		item.data=0;
		assert(run(QueryI915,query)==B_NOT_SUPPORTED && !item.size);
		int hz=-1;
		Get hzQuery{51,0,uintptr_t(&hz)};
		assert(run(GetI915,hzQuery)==B_NOT_SUPPORTED && hz==-1);
		assert(NativeRcsFile::release(file)==B_OK && !q.retained() && !draws);
		_exit(0);
	}
	int absentStatus=0;
	assert(waitpid(unknown,&absentStatus,0)==unknown
		&& WIFEXITED(absentStatus) && !WEXITSTATUS(absentStatus));
	assert(q.setup(owner,backing,picture) && q.provider()->fixedSceneOnly);
	assert(!q.provider()->ready(q.provider()->cookie,generation+1));
	assert(!q.setup(owner,backing,picture));
	paused=true;
	Job j{generation,1,1,1,0,1296,8,bindings};
	j.slot=1;
	assert(!rcs_detail::shape(j));
	j.slot=0;
	const auto* vm=backing.snapshot(epoch,j);
	assert(vm && rcs_detail::admitted(*vm));
	for (unsigned i=0;i<8;++i) {
		auto* data=static_cast<uint32_t*>(const_cast<void*>(vm->image()->objects[i].storage));
		for (unsigned n=0;n<1024;++n) {
			data[n]^=1;
			assert(!rcs_detail::admitted(*vm));
			data[n]^=1;
		}
		bindings[i].gpuVa+=4096;
		assert(!rcs_detail::shape(j));
		bindings[i].gpuVa-=4096;
		bindings[i].writable=!bindings[i].writable;
		assert(!rcs_detail::shape(j));
		bindings[i].writable=!bindings[i].writable;
	}
	assert(rcs_detail::admitted(*vm) && backing.cancel(epoch));
	paused=false;
	// Run exactly the app_server wire sequence over a single file,
	// including the post-retirement independent client readback.
	for (unsigned fault=0;fault<7;++fault) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			n150_gl::RcsReceipt receipt{};
			unsigned queries=0,reads=0;
			const auto bridge=[&](int fd,uint32_t op,void* arg,size_t size)->status_t {
				assert(fd==77);
				if (fault==1 && op==Write) return B_BAD_DATA;
				const auto rc=NativeRcsFile::control(file,q.provider(),31,generation,op,arg,size);
				if (rc!=B_OK) return rc;
				if (op==Query && ++queries==3 && fault==2)
					static_cast<n150_gl::RcsReceipt*>(arg)->openGeneration++;
				if (op==Read && ++reads==fault-2) {
					const auto* t=static_cast<n150_gl::scene_wire::Transfer*>(arg);
					reinterpret_cast<uint32_t*>(t->data)[45]^=1;
				}
				if (fault==5 && op==Close) return B_BAD_DATA;
				return B_OK;
			};
			const bool result=n150_gl::scene_wire::run(77,generation+(fault==6),receipt,bridge);
			assert(result==(fault==0) && receipt.valid()==result);
			assert(!q.retained() && !paused && draws==unsigned(fault!=1 && fault!=6));
			assert(NativeRcsFile::release(file)==B_OK);
			for (unsigned k=3;k<16;++k) assert(!areas[k]);
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	int isolation=-1;
	Get get{50,0,uintptr_t(&isolation)};
	assert(run(GetI915,get)==B_OK && !isolation);
	get.key=51;
	assert(run(GetI915,get)==B_NOT_SUPPORTED);
	Pair context{};
	assert(run(ContextCreate,context)==B_OK);
	Param param{context.id,0,9,1};
	assert(run(SetParam,param)==B_OK);
	Object objects[8]{};
	for (unsigned i=0;i<8;++i) {
		Gem bo{4096,0,0};
		assert(run(Create,bo)==B_OK);
		Transfer t{bo.handle,0,0,4096,uintptr_t(baseline[i])};
		assert(run(Write,t)==B_OK);
		objects[i]={bo.handle,0,0,0,kRcsBase+i*4096,i<6 ? 0x58u:0x5cu,{}};
	}
	ExecBuffer exec{uintptr_t(objects),8,0,1296,0,0,0,0,0x41801,context.id,0};
	for (unsigned m=NoBegin;m<=LostPin;++m) {
		const auto forked=fork();
		assert(forked>=0);
		if (!forked) {
			mode=Mode(m);
			if (mode==Changed) static_cast<uint32_t*>(areas[3])[8]^=1;
			const auto rc=run(Exec,exec);
			if (mode==Changed || mode==NoBegin || mode==NoLoad || mode==Mismatch) {
				assert(rc==B_NOT_SUPPORTED && !q.retained() && !paused);
				assert(ends==(mode==NoBegin ? 0u:1u));
				assert(draws==unsigned(mode==NoLoad || mode==Mismatch));
				assert(NativeRcsFile::release(file)==B_OK);
			} else {
				assert(rc==B_BAD_DATA && q.retained() && paused);
				assert(NativeRcsFile::release(file)==B_BUSY);
			}
			_exit(0);
		}
		int status=0;
		assert(waitpid(forked,&status,0)==forked && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	assert(run(Exec,exec)==B_OK && !paused && q.retained());
	Ticket wrong{generation+1,1,1},out{};
	assert(q.provider()->observe(q.provider()->cookie,wrong,0,out)==Event::Refused && !out.cookie);
	n150_gl::RcsReceipt receipt{};
	assert(run(Query,receipt)==B_OK && receipt.completed==1 && receipt.submitted==1);
	assert(receipt.openGeneration==generation && !q.retained() && draws==1 && ends==1);
	uint32_t image[1024]{};
	Transfer t{objects[6].handle,0,0,4096,uintptr_t(image)};
	assert(run(Read,t)==B_OK && rcs_detail::matchesPicture(image));
	assert(run(Exec,exec)==B_NOT_SUPPORTED && !q.retained() && !paused);
	assert(NativeRcsFile::release(file)==B_OK);
	live=false;
	assert(backing.discard()==B_OK);
	for (auto* p:areas) assert(!p);
	puts("PASS restricted GEM snapshot 8192 word mutations, 17 layout faults, 9 return paths, 7 client checks, host Picture double only GPU=NOT_RUN");
}
