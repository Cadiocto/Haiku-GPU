// SPDX-License-Identifier: MIT
// Kernel arena and cache implementation with host memory service mocks.
// Never switches a VT-d root, submits commands or reports GPU success.
#include "NativeRcsIrisBacking.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>

using namespace n150_copy;
namespace {
constexpr uint64_t epoch=701,base=0x2000000;
enum class Stage { Building,Live,Detached };
Stage stage=Stage::Building;
enum Failure { None,Denied,Boot,Prior,Alias,Fragment,Drift,Location,Refuse,Drop } failure;
constexpr unsigned counts[]{8,65,66};
alignas(4096) uint64_t pinned[3][66][512],in[65][512],out[66][512];
unsigned allocated;
bool retired;
bool areas[3];
VtdPredecessor old;
constexpr DmaRange forbidden{0x800000,0x200000},boot{0xb00000,0x100000};
constexpr AddressRestrictions limits{&forbidden,1,kVaLimit};
const RcsIrisDomain domain{&old,epoch,{base,143*4096},boot,{limits,limits},&old,VtdAw::Four,
	[](void*,uint64_t e){ return e==epoch && stage==Stage::Building; },
	[](void*,uint64_t e){ return e==epoch && stage==Stage::Live; },
	[](void*,uint64_t e){ return e==epoch && stage==Stage::Detached; },
	[](void*,uint64_t e,const rcs_file::Ticket& t) {
		return retired && e==epoch && ((t.generation==7 && t.sequence==9 && t.cookie==70)
			|| (t.generation==8 && t.sequence==1 && t.cookie==72));
	}};
VtdMapPlan plan;
const rcs_file::Binding objects[]{
	{1,sizeof(in),0x400000,false,in},{2,sizeof(out),0x500000,true,out}};
const rcs_file::Job job{7,9,2,1,0,8,2,objects};
const rcs_file::Ticket generated{7,9,70};
}
area_id create_area(const char* label,void** out,unsigned spec,size_t bytes,unsigned lock,unsigned prot)
{
	assert(!strcmp(label,"N150 Iris private VM") && allocated<3 && stage==Stage::Building);
	const unsigned n=allocated;
	assert(spec==B_ANY_KERNEL_ADDRESS && bytes==counts[n]*4096 && lock==B_FULL_LOCK);
	assert(prot==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA) && !areas[n]);
	if (failure==Refuse && n==2) return B_NO_MEMORY;
	*out=pinned[n];
	areas[allocated++]=true;
	return n;
}
status_t delete_area(area_id id)
{
	assert(id>=0 && id<3 && areas[id] && stage!=Stage::Live);
	if (failure==Drop && id==1) return B_BUSY;
	areas[id]=false;
	return B_OK;
}
status_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(bytes==4096 && count==1);
	for (unsigned i=0;i<3;++i) {
		const auto at=uintptr_t(ptr)-uintptr_t(pinned[i]);
		if (at>=counts[i]*4096u) continue;
		assert(!(at&4095) && areas[i]);
		out->size=4096;
		out->address=0x4000000+0x100000*i+at+(at/16384)*4096;
		if (failure==Fragment) out->address+=at;
		if (i==2 && at==4096) {
			if (failure==Denied) out->address=forbidden.start;
			if (failure==Boot) out->address=boot.start;
			if (failure==Prior) out->address=old.pages[0].physical;
			if (failure==Alias) out->address=0x4000000;
			if (failure==Location) out->address=base;
			if (failure==Drift) out->address+=4096;
		}
		return B_OK;
	}
	assert(false);
	return B_BAD_DATA;
}
int main()
{
	old.count=1;
	old.pages[0].physical=0x1000000;
	for (unsigned i=0;i<=Refuse;++i) {
		NativeRcsIrisBacking owner;
		failure=Failure(i);
		stage=Stage::Building;
		allocated=0;
		plan.count=0;
		assert(preserveIdentity(plan,{0xe00000,4096}));
		assert(appendVtdPrivate(plan,0x3000000,0x3500000));
		if (failure==Fragment) for (unsigned j=0;j<90;++j)
			assert(appendVtdPrivate(plan,0x3100000+j*4096,0x3400000+j*4096));
		const auto before=plan;
		const auto rc=owner.reserve(domain,plan,8,65,66,3);
		if (failure!=None) {
			assert(rc!=B_OK && !memcmp(&before,&plan,sizeof(plan)));
			assert(owner.discard()==B_OK && !areas[0] && !areas[1] && !areas[2]);
			continue;
		}
		assert(rc==B_OK && plan.count==38 && owner.releasable());
		assert(owner.cleanForOpen(&old,epoch,plan));
		assert(!owner.cleanForOpen(&old,epoch+1,plan) && !owner.cleanForOpen(&plan,epoch,plan));
		plan.maps[1].access=VtdAccess::ReadWrite;
		assert(!owner.cleanForOpen(&old,epoch,plan));
		plan.maps[1].access=VtdAccess::Read;
		for (unsigned j=0;j<3;++j) {
			auto& last=pinned[j][counts[j]-1][511];
			last=1;
			assert(!owner.cleanForOpen(&old,epoch,plan));
			last=0;
		}
		unsigned read=0,write=0;
		for (size_t j=1;j+1<plan.count;++j) {
			const auto& m=plan.maps[j];
			assert(m.iova>=base+4096 && m.iova+m.pageCount*4096<=base+142*4096);
			if (m.access==VtdAccess::Read) read+=m.pageCount;
			else write+=m.pageCount;
		}
		assert(read==73 && write==66);
		alignas(4096) static uint64_t image[32][512];
		VtdSlPage pages[32]{};
		for (unsigned j=0;j<32;++j) pages[j]={image[j],0x6000000+j*4096};
		VtdSlImage proof{};
		assert(buildVtdSecondLevel(pages,32,plan.maps,plan.count,39,proof,VtdAw::Four));
		assert(!owner.snapshot(epoch,job) && owner.discard()==B_BUSY);
		stage=Stage::Live;
		assert(!owner.snapshot(epoch+1,job) && owner.snapshot(epoch,job));
		failure=Drift;
		assert(!owner.bind(epoch,generated));
		assert(owner.cancel(epoch));
		assert(!owner.cleanForOpen(&old,epoch,plan));
		assert(!owner.scrubRejected(epoch+1));
		const auto fault=fork();
		assert(fault>=0);
		if (!fault) {
			assert(!owner.scrubRejected(epoch) && !owner.releasable());
			failure=None;
			assert(!owner.scrubRejected(epoch) && !owner.snapshot(epoch,job));
			assert(owner.discard()==B_BUSY);
			_exit(0);
		}
		int result=0;
		assert(waitpid(fault,&result,0)==fault && WIFEXITED(result) && !WEXITSTATUS(result));
		failure=None;
		assert(owner.scrubRejected(epoch) && owner.cleanForOpen(&old,epoch,plan));
		in[0][0]=42;
		const auto* snapshot=owner.snapshot(epoch,job);
		assert(snapshot && snapshot->root()==base+4096 && snapshot->tables()==8);
		assert(!owner.scrubRejected(epoch) && owner.bind(epoch,generated));
		assert(!owner.scrubRejected(epoch));
		assert(!owner.releasable() && !owner.cancel(epoch) && owner.discard()==B_BUSY);
		assert(!owner.restore(epoch,{7,9,71}));
		pinned[2][65][511]=7;
		assert(!owner.restore(epoch,generated) && !out[65][511]);
		retired=true;
		assert(owner.restore(epoch,generated) && out[65][511]==7);
		assert(owner.releasable() && owner.discard()==B_BUSY);
		assert(!owner.cleanForOpen(&old,epoch,plan));
		assert(!owner.scrubRejected(epoch) && pinned[2][65][511]==7);
		assert(!owner.releaseGeneration(epoch+1,generated));
		assert(!owner.releaseGeneration(epoch,{7,9,71}));
		retired=false;
		assert(!owner.releaseGeneration(epoch,generated) && pinned[2][65][511]==7);
		retired=true;
		failure=Drift;
		assert(!owner.releaseGeneration(epoch,generated));
		failure=None;
		auto next=job;
		next.sequence=10;
		assert(!owner.snapshot(epoch,next));
		assert(owner.releaseGeneration(epoch,generated) && !owner.releaseGeneration(epoch,generated));
		assert(owner.cleanForOpen(&old,epoch,plan));
		for (unsigned i=0;i<3;++i)
			for (unsigned j=0;j<counts[i];++j)
				for (const auto word:pinned[i][j]) assert(!word);
		assert(!owner.snapshot(epoch,next));
		next.generation=8;
		next.sequence=1;
		assert(owner.snapshot(epoch,next) && owner.cancel(epoch));
#ifdef N150_DESKTOP_IRIS
		constexpr RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
		alignas(4096) static uint64_t global[kRcsGlobalPages][512];
		DmaPage ggtt[kRcsGlobalPages]{};
		for (unsigned i=0;i<kRcsGlobalPages;++i) ggtt[i]={global[i],0x7000000+8192*i};
		const uint32_t tail[8]{0x7a000004,0x4020,0x500000,0,13,0,0x05000000,0};
		memcpy(in[0],tail,sizeof(tail));
		next.bytes=sizeof(tail);
		const rcs_file::Ticket done{8,1,72};
		auto* privateVm=owner.snapshot(epoch,next);
		RcsIrisContext ctx;
		assert(privateVm && ctx.stage(profile,{0x10000,4096},{0x20000,65536},ggtt,*privateVm,done));
		assert(!owner.bindIris(epoch,generated,ctx));
		assert(owner.bindIris(epoch,done,ctx));
		const auto oldValue=out[0][0];
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			assert(!owner.restore(epoch,done) && out[0][0]==oldValue);
			pinned[2][0][0]=13;
			assert(!owner.restore(epoch,done) && !owner.releasable());
			assert(out[0][0]==oldValue && owner.discard()==B_BUSY);
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
		pinned[2][0][0]=13;
		retired=false;
		assert(!owner.restore(epoch,done) && out[0][0]==oldValue);
		retired=true;
		assert(owner.restore(epoch,done) && out[0][0]==13);
		assert(owner.releaseGeneration(epoch,done));
		puts("PASS bound Iris fine fence and eviction both required before copyback, fixture only");
#endif
		stage=Stage::Detached;
		failure=Drop;
		assert(owner.discard()==B_BUSY && !areas[0] && areas[1] && areas[2]);
		failure=None;
		assert(owner.discard()==B_OK && !areas[0] && !areas[1] && !areas[2]);
	}
	puts("PASS Iris first pre-LOAD cancellation, full scrub, stale epoch, prior ticket, DMA drift, GPU=NOT_RUN");
	puts("PASS Iris private arena 139 pages 36 runs, 73 RO 66 RW, VT-d 4-level plan, 8 refusals, drift, full scrub, reopen and detached retry, RAM only GPU=NOT_RUN");
}
