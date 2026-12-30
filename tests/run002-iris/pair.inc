// SPDX-License-Identifier: MIT
// Full private copy + cache handoff. The simulated producer changes RAM
// only after bind. No engine submission and no executable shader here.
#include "NativeRcsIrisQueue.h"
namespace {
// Forked graphics fixtures replace only the read-only payload arena.
unsigned nPages[]={128,1024,128};
uint64_t* banks[]={tables[0],data[0],result[0]};
unsigned opened=0,closed=0;
bool attached=false;
Ticket evicted{};
constexpr uint64_t epoch=303;
constexpr AddressRestrictions exclusions{&denied,1,kVaLimit};
VtdPredecessor old;
VtdMapPlan plan;
NativeRcsIrisBacking owner;
}
#include "cpu-resources.inc"
#include "queue.inc"
#include "window.inc"
#include "session.inc"
namespace {
const RcsIrisDomain domain{&old,epoch,{root-4096,1284*4096},{0xb00000,0x100000},
	{exclusions,exclusions},&old,VtdAw::Four,
	[](void*,uint64_t e){ return e==epoch && !attached; },
	[](void*,uint64_t e){ return e==epoch && attached && (!win::client || ctl::paused); },
	[](void*,uint64_t e){ return e==epoch && !attached; },
	[](void*,uint64_t e,const Ticket& t){
		if (win::use) return attached && win::desktop.retiredIris(e,t);
		if (execution) return attached && irisQueue.retired(e,t);
		return e==epoch && attached && t.cookie && evicted.cookie==t.cookie
			&& evicted.generation==t.generation && evicted.sequence==t.sequence;
	}};
}
area_id create_area(const char* label,void** out,unsigned spec,size_t bytes,unsigned lock,unsigned prot)
{
	if (win::client && !strcmp(label,"N150 GEM staging"))
		return ctl::allocate(out,bytes);
	if (win::use && !strcmp(label,"N150 desktop RCS")) {
		assert(!attached && !win::allocated && bytes==sizeof(win::area));
		win::allocated=true;
		*out=win::area;
		return 1234;
	}
	assert(!attached && !strcmp(label,"N150 Iris private VM") && opened<3);
	assert(spec==B_ANY_KERNEL_ADDRESS && bytes==4096*nPages[opened] && lock==B_FULL_LOCK);
	assert(prot==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*out=banks[opened];
	return opened++;
}
status_t delete_area(area_id id)
{
	if (id>=2000) return ctl::drop(id);
	if (id==1234) {
		assert(!attached && win::allocated && !win::held && !win::bound);
		win::allocated=false;
		return B_OK;
	}
	assert(!attached && id==int(closed++));
	return B_OK;
}
status_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(n==4096 && count==1);
	const auto offset=uintptr_t(ptr)-uintptr_t(win::area);
	if (win::allocated && offset<sizeof(win::area)) {
		assert(!(offset&4095));
		out->size=n;
		out->address=win::pa+offset;
		return B_OK;
	}
	for (unsigned i=0;i<3;++i) {
		const auto at=uintptr_t(ptr)-uintptr_t(banks[i]);
		if (at>=nPages[i]*4096) continue;
		assert(!(at&4095));
		out->size=n;
		out->address=0x4000000+0x800000*i+at;
		return B_OK;
	}
	return B_BAD_DATA;
}
static void checkBackingPair(unsigned repeats=0,unsigned priorTag=0)
{
	assert(!repeats || win::client);
	const unsigned jobs=2+repeats;
	old.count=1;
	old.pages[0].physical=0x1000000;
	assert(preserveIdentity(plan,{0xe00000,4096}));
	if (win::use) assert(win::globals.reserve(epoch,win::dma,{exclusions,exclusions})==B_OK);
	assert(owner.reserve(domain,plan,128,1024,128,3)==B_OK && opened==3);
	attached=true;
	cpuResources.init();
	const RcsIrisProgram reference{cpuResources.reference,sizeof(cpuResources.reference)};
	for (unsigned cycle=1;cycle<=2;++cycle) {
		const unsigned gen=19+cycle;
		memset(file,0,sizeof(file));
		identifier(file[32]);
		if (win::client) ctl::openClient(gen,reference);
		for (unsigned slot=0;slot<=1;++slot) {
			const auto len=slot?768u:448u;
			Binding bos[]={{slot?10u:8u,131072,slot?0x7effdbb000ull:0x7effddc000ull,false,file[0]},
				{3,4096,0x7effdff000,true,file[32]},
				{5,524288,0x13f780000,false,file[546]},
				{14,16384,0x7effd96000,true,file[674]},
				{6,65536,0x1ff7ef000,false,file[678]},
				{13,65536,0xfffef000,false,file[694]},
				{15,65536,0x27fff0000,false,file[710]},
				{1,2097152,0x7effe00000,false,file[33]},
				{slot?9u:7u,4096,slot?0x7effddb000ull:0x7effdfe000ull,true,file[545]}};
			if (!slot) { bos[2]=bos[7]; bos[3]=bos[8]; }
			memset(file[0],0,131072);
			memset(file[545],0,4096);
			frame(reinterpret_cast<uint32_t*>(file[0]),slot,len,bos);
			auto* input=reinterpret_cast<uint32_t*>(file[674]);
			for (unsigned i=0;i<3072;++i) input[i]=gen+i;
			cpuResources.supply(slot,bos,len);
			const Ticket t{gen,slot+1,100*cycle+slot};
			const Job job{gen,slot+1,31+cycle,30+cycle,0,len,slot?9u:4u,bos,slot};
			if (win::client) {
				const unsigned tag=jobs*(cycle-1)+slot+1;
				ctl::issue(job,tag);
				// Repeat the already decoded full control profile. Only the
				// terminal immediate and the guarded input change. This models
				// complete state resubmission, not a shortened Mesa batch.
				if (slot) for (unsigned i=1;i<=repeats;++i) {
					auto* words=reinterpret_cast<uint32_t*>(file[0]);
					assert(words[736/4]==0x7a000004 && words[736/4+4]==i);
					words[736/4+4]=i+1;
					for (unsigned j=0;j<3072;++j) input[j]=gen+i*65536+j;
					auto again=job;
					again.sequence+=i;
					ctl::issue(again,tag+i);
				}
				continue;
			}
			if (win::use) {
				win::frame(job,t,slot?reference:RcsIrisProgram{},priorTag+2*(cycle-1)+slot+1);
				evicted=t;
				for (unsigned i=0;i<3072;++i)
					assert(input[i]==((i+gen)^(slot && i==1535 ? 0x9e3779b9u:0u)));
				continue;
			}
			const auto* snapshot=owner.snapshot(epoch,job);
			RcsIrisContext image;
			assert(snapshot && image.stage(profile,ring,ctx,pages,*snapshot,t));
			if (slot) assert(!owner.bindIris(epoch,t,image));
			assert(owner.bindIris(epoch,t,image,slot?reference:RcsIrisProgram{}));
			assert(!owner.cancel(epoch) && !owner.releasable() && !owner.releaseGeneration(epoch,t));
			if (execution) {
				dispatchPair(t,2*(cycle-1)+slot+1,slot);
				evicted=t;
				assert(file[545][0]==1 && owner.releasable());
			} else {
				result[slot?5:1][0]=1;
				auto* ssbo=reinterpret_cast<uint32_t*>(result[1]);
				if (slot) ssbo[1535]^=0x9e3779b9;
				assert(!owner.restore(epoch,t) && !file[545][0] && input[1535]==gen+1535);
				evicted=t;
				if (slot) {
					const auto child=fork();
					assert(child>=0);
					if (!child) {
						auto* program=page(snapshot->image()->objects,0xfffef000,65536);
						program[16383]^=1;
						assert(!owner.restore(epoch,t));
						program[16383]^=1;
						assert(!owner.restore(epoch,t) && !owner.releasable());
						assert(!file[545][0] && input[1535]==gen+1535);
						_exit(0);
					}
					int code=0;
					assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
				}
				assert(owner.restore(epoch,t) && file[545][0]==1 && owner.releasable());
			}
			assert(!owner.snapshot(epoch,job) && !owner.restore(epoch,t));
			for (unsigned i=0;i<3072;++i)
				assert(input[i]==((i+gen)^(slot && i==1535 ? 0x9e3779b9u:0u)));
		}
		if (win::client) ctl::closeClient(jobs);
		else assert(owner.releaseGeneration(epoch,evicted));
		for (unsigned i=0;i<3;++i)
			for (unsigned j=0;j<nPages[i]*512;++j) assert(!banks[i][j]);
	}
	attached=false;
	if (win::use) assert(win::sets==2*(2*jobs-1)*18 && win::globals.discard()==B_OK && !win::allocated);
	assert(owner.discard()==B_OK && closed==3);
	puts("PASS bound Iris render -> compute twice, 6144 words, stale eviction and post-bind drift quarantined, private scrub, simulated GPU writes");
}
