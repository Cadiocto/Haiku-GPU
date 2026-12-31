// SPDX-License-Identifier: MIT
// Kernel file logic with a memory-only provider. No GPU or command parsing.
#include "NativeRcsFile.h"
#include "NativeRcsIrisVm.h"
#include <cassert>
#include <cstdio>
#include <sys/wait.h>
#include <initializer_list>
#include <unistd.h>
using namespace n150_copy;
using namespace n150_copy::rcs_file;
namespace {
team_id current=19;
bool complete,stale,badInfo,deny,finishOnWait;
unsigned submitted;
void* copyFault;
void* areas[8]{};
area_id cloned=-1;
bool ready(void*,uint64_t id) { return !deny && (id==7 || id==9); }
bool identify(void*,Device& d) {
	d={128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{uint32_t(badInfo),0}};
	return true;
}
Hardware fixture{19200000,6,{0xfff,0xfff},true};
bool hardware(void*,Hardware& h) { h=fixture; return true; }
alignas(4096) uint64_t pageTables[4096],privateInput[512],privateOutput[1024];
constexpr DmaRange denied{0,0x100000};
RcsIrisPool snapshots{{pageTables,{0x100000,sizeof(pageTables)}},
	{privateInput,{0x200000,sizeof(privateInput)}},
	{privateOutput,{0x300000,sizeof(privateOutput)}},&denied,1,3};
NativeRcsIrisVm renderSpace;
int readerCase=-1;
unsigned lastShared=0;
bool badShared;
uint64_t receiptCookie(unsigned seq) { return lastShared ? UINT64_C(0x5ac00000)+67*seq:seq; }
Event submit(void*,const Job& job,Ticket& out) {
	if (readerCase>=0 && job.sequence==5) {
		assert(job.previousCookie==uint64_t(readerCase==0 ? 4:0));
		return Event::Refused;
	}
	if (lastShared && job.sequence>=5) {
		const bool invalid=badShared && job.sequence==lastShared;
		assert(job.previousCookie==(invalid ? 0:receiptCookie(job.sequence-1)));
		if (invalid) return Event::Refused;
	}
	assert(job.generation==7 && job.sequence==submitted+1 && job.count==2);
	// Prefix from both desktop reference runs. Later requests exercise
	// the legacy alias and the explicit map independently.
	static constexpr unsigned observed[]={0,1,0,1};
	assert(job.slot==(job.sequence<=4 ? observed[job.sequence-1]:unsigned(!lastShared && job.sequence%4==0)));
	assert(job.context && job.vm && job.objects[1].writable && !job.objects[0].writable);
	assert(job.objects[0].bytes==4096 && job.objects[1].bytes==8192);
	assert(*static_cast<const uint32_t*>(job.objects[0].storage)==0x12345678);
	assert(renderSpace.snapshot(job,snapshots) && renderSpace.intact());
	assert(renderSpace.image()->slot==job.slot);
	assert(renderSpace.input(job.objects[0].gpuVa,job.bytes)==privateInput);
	assert(renderSpace.writable(job.objects[1].gpuVa,job.objects[1].bytes));
	assert(renderSpace.image()->objects[1].storage!=job.objects[1].storage);
	out={job.generation,job.sequence,receiptCookie(++submitted)};
	assert(renderSpace.bind(out));
	complete=false;
	return Event::Queued;
}
int64_t now=1000,limit;
bool resetActive;
Event observe(void*,const Ticket& in,int64_t until,Ticket& out) {
	limit=until;
	if (until>0) now+=50;
	if (!complete && !(finishOnWait && until==INT64_MAX)) return Event::Pending;
	out=in;
	if (stale) {
		++out.generation;
		assert(!renderSpace.restore(out));
	} else {
		// Exercise the memory contract of the fixture, never a GPU fence.
		privateOutput[0]=out.sequence;
		assert(renderSpace.restore(out));
	}
	return Event::Completed;
}
RcsFileProvider provider{&current,ready,identify,hardware,submit,observe};
NativeRcsFile *file,*other;
template<class T> status_t run(uint32_t op,T& req) {
	return NativeRcsFile::control(file,&provider,19,7,op,&req,sizeof(req));
}
}
team_id team_get_current_team_id() { return current; }
status_t user_memcpy(void* p,const void* from,size_t bytes) {
	if (!p || !from || p==copyFault) return B_BAD_DATA;
	memcpy(p,from,bytes);
	return B_OK;
}
area_id create_area(const char*,void** ptr,unsigned,size_t bytes,unsigned,unsigned) {
	for (unsigned i=0;i<8;++i) if (!areas[i]) {
		*ptr=areas[i]=malloc(bytes);
		return i;
	}
	return B_NO_MEMORY;
}
status_t delete_area(area_id id) {
	assert(id>=0 && id<8 && areas[id] && cloned!=id);
	free(areas[id]);
	areas[id]=nullptr;
	return B_OK;
}
area_id vm_clone_area(team_id team,const char*,void** out,unsigned,unsigned,unsigned,area_id id,bool) {
	assert(team==19 && cloned==-1 && areas[id]);
	*out=areas[id];
	cloned=id;
	return id+10;
}
status_t get_area_info(area_id id,area_info* out) {
	assert(id==10+cloned);
	*out={19,areas[cloned],B_READ_AREA|B_WRITE_AREA};
	return B_OK;
}
status_t vm_change_clones_to_null_areas(area_id id) { assert(id==cloned); return B_OK; }
status_t vm_delete_area(team_id team,area_id id,bool) {
	assert(id==10+cloned && team==19);
	cloned=-1;
	return B_OK;
}

int main(int argc,char** argv) {
	unsigned refuseAt=0;
	char trailing=0;
	const bool captured=(argc==3 || argc==4) && !strcmp(argv[1],"--captured-file");
	const bool resetWait=argc==4 && !strcmp(argv[3],"reset");
	const bool rebindPeer=argc==4 && !strcmp(argv[3],"rebind");
	if (argc!=1 && (!captured || sscanf(argv[2],"%u%c",&refuseAt,&trailing)!=1
		|| (refuseAt && (refuseAt<5 || refuseAt>35))
		|| (argc==4 && (!refuseAt || (!resetWait && !rebindPeer))))) return 2;
	n150_gl::RcsReceipt receipt{};
	assert(NativeRcsFile::control(file,nullptr,19,7,Query,&receipt,0)==B_NOT_SUPPORTED && !file);
	assert(NativeRcsFile::control(file,&provider,19,7,Query,&receipt,1)==B_BAD_VALUE && !file);
	fixture.contextIsolation=false;
	assert(run(Query,receipt)==B_NOT_SUPPORTED && !file);
	fixture.contextIsolation=true;
	fixture.dss=7;
	assert(run(Query,receipt)==B_NOT_SUPPORTED && !file);
	fixture.dss=6;
	assert(NativeRcsFile::control(file,&provider,19,7,Query,&receipt,0)==B_OK && receipt.valid());
	assert(receipt.openGeneration==7 && !receipt.submitted && !receipt.completed);
	assert(NativeRcsFile::control(file,&provider,19,9,Query,&receipt,0)==B_NOT_ALLOWED);
	assert(NativeRcsFile::control(file,&provider,19,7,Query,
		reinterpret_cast<void*>((UINT64_C(1)<<47)-1),0)==B_BAD_VALUE);
	current=20;
	assert(run(Query,receipt)==B_NOT_ALLOWED);
	current=19;
	Device d{};
	assert(run(Info,d)==B_OK && d.file[0]==7);
	badInfo=true;
	assert(run(Info,d)==B_NOT_ALLOWED);
	badInfo=false;
	Version version{};
	assert(run(VersionOp,version)==B_OK && version.nameLen==4);
	char name[5]{},desc[32]{};
	version.name=uintptr_t(name);
	version.desc=uintptr_t(desc);
	assert(run(VersionOp,version)==B_OK && !strcmp(name,"i915") && *desc);
	Cap cap{0x13,0};
	assert(run(GetCap,cap)==B_OK && cap.value==1);
	int32_t response=0;
	Get get{51,0,uintptr_t(&response)};
	assert(run(GetI915,get)==B_OK && response==19200000);
	get.key=50;
	assert(run(GetI915,get)==B_OK && response==1);
	get.value=UINT64_C(1)<<47;
	assert(run(GetI915,get)==B_BAD_VALUE);
	get.value=uintptr_t(&response);
	get.key=999;
	assert(run(GetI915,get)==B_NOT_SUPPORTED);
	Param gtt{0,0,3,0};
	assert(run(GetParam,gtt)==B_OK && gtt.value==(UINT64_C(1)<<39));
	Topology topo{};
	Item item{1,0,0,0};
	Items items{1,0,uintptr_t(&item)};
	assert(run(QueryI915,items)==B_OK && item.size==sizeof(topo));
	item.data=uintptr_t(&topo);
	--item.size;
	assert(run(QueryI915,items)==B_BAD_VALUE);
	++item.size;
	assert(run(QueryI915,items)==B_OK && topo.sliceMask==1 && topo.subMask==3
		&& topo.euMasks[0]==0xfff && topo.euMasks[1]==0xfff && !topo.euMasks[2]);
	Engines engines{};
	item={2,sizeof(engines),0,uintptr_t(&engines)};
	assert(run(QueryI915,items)==B_OK && engines.count==1 && !engines.engineClass && !engines.instance);
	item.data=1;
	assert(run(QueryI915,items)==B_BAD_VALUE);
	item.id=4;
	assert(run(QueryI915,items)==B_NOT_SUPPORTED);
	Vm vm{};
	assert(run(VmCreate,vm)==B_OK && vm.id>1);
	// Pinned Iris i915/iris_bufmgr.c queries the context-0 VM, then
	// i915/iris_batch.c uses the legacy context path on a single RCS.
	Param global{0,0,9,0};
	assert(run(GetParam,global)==B_OK && global.value==1);
	Vm reserved{0,0,uint32_t(global.value)};
	assert(run(VmDestroy,reserved)==B_NOT_ALLOWED && run(SetParam,global)==B_BAD_VALUE);
	Pair legacy{};
	assert(run(ContextCreate,legacy)==B_OK);
	Param set{legacy.id,0,8,0};
	assert(run(SetParam,set)==B_OK);
	set.param=9;
	set.value=global.value;
	assert(run(SetParam,set)==B_OK);
	set.value=0;
	assert(run(GetParam,set)==B_OK && set.value==global.value);
	Extension ex[3]{};
	uint32_t map[4]{};
	ex[0].next=uintptr_t(&ex[1]);
	ex[0].param={0,12,10,uintptr_t(map)};
	ex[1].next=uintptr_t(&ex[2]);
	ex[1].param={0,0,8,0};
	ex[2].param={0,0,9,vm.id};
	Context ctx{0,1,uintptr_t(ex)};
	ex[2].next=uintptr_t(ex);
	assert(run(ContextExt,ctx)==B_BAD_VALUE);
	ex[2].next=0;
	map[2]=1;
	assert(run(ContextExt,ctx)==B_BAD_VALUE);
	map[2]=0;
	Context single=ctx;
	assert(run(ContextExt,single)==B_OK);
	ex[0].param.size=16;
	map[3]=1;
	assert(run(ContextExt,ctx)==B_BAD_VALUE);
	map[3]=1u<<16;
	assert(run(ContextExt,ctx)==B_BAD_VALUE);
	map[3]=0;
	assert(run(ContextExt,ctx)==B_OK);
	Param p{ctx.id,0,9,0};
	assert(run(GetParam,p)==B_OK && p.value==vm.id && run(VmDestroy,vm)==B_BUSY);
	assert(run(SetParam,p)==B_OK);
	Timestamp stamp{0x2358,77};
	assert(run(RenderTime,stamp)==B_BAD_VALUE && stamp.ticks==77);
	stamp.selector=0x2359;
	assert(run(RenderTime,stamp)==B_NOT_SUPPORTED);
	provider.timestamp=[](void*,uint64_t g,uint64_t& ticks) {
		assert(g==7);
		ticks=UINT64_C(0x300001234);
		return true;
	};
	assert(run(RenderTime,stamp)==B_OK && stamp.ticks==UINT64_C(0x300001234));
	ResetStats stats{ctx.id,0,{},0};
	assert(run(Stats,stats)==B_NOT_SUPPORTED);
	provider.resetStats=[](void*,uint64_t g,uint32_t c,ResetCounts& out) {
		assert(g==7 && c);
		out={2,unsigned(resetActive),0};
		return true;
	};
	assert(run(Stats,stats)==B_OK && stats.counters.total==2 && !stats.counters.active);
	stats.flags=1;
	assert(run(Stats,stats)==B_BAD_VALUE);
	stats.flags=0;
	Gem a{4095,0,0},b{4097,0,0};
	copyFault=&a;
	assert(run(Create,a)==B_BAD_DATA && !areas[0]);
	copyFault=nullptr;
	assert(run(Create,a)==B_OK && run(Create,b)==B_OK);
	Aperture ap{};
	assert(run(ApertureOp,ap)==B_OK && ap.size-ap.available==a.size+b.size);
	Advice advice{a.handle,1,0};
	assert(run(Advise,advice)==B_OK && advice.retained==1);
	Domain dom{a.handle,1,0};
	assert(run(SetDomain,dom)==B_OK);
	dom.reads=0x40;
	assert(run(SetDomain,dom)==B_NOT_SUPPORTED);
	Pair cache{a.handle,1};
	assert(run(SetCaching,cache)==B_OK);
	uint32_t word=0x12345678;
	Transfer t{a.handle,0,4093,4,uintptr_t(&word)};
	assert(run(Write,t)==B_BAD_VALUE);
	t.offset=0;
	assert(run(Write,t)==B_OK);
	word=0;
	assert(run(Read,t)==B_OK && word==0x12345678);
	t.data=UINT64_C(1)<<47;
	assert(run(Write,t)==B_BAD_VALUE && run(Read,t)==B_BAD_VALUE);
	t.data=uintptr_t(&word);
	Offset o{a.handle,0,0,2,0};
	assert(run(MmapOffset,o)==B_OK);
	CpuMap m{o.offset,a.size,1,0,0};
	assert(run(Map,m)==B_OK && m.address==uintptr_t(areas[0]));
	assert(run(Unmap,m.address)==B_OK && cloned==-1);
	Pair fence{};
	assert(run(SyncCreate,fence)==B_OK);
	SyncWait w{uintptr_t(&fence.id),0,1,2,0,0,0};
	assert(run(Wait,w)==-ETIME);
	Pair signal{fence.id,2};
	Object objects[]={{a.handle,0,0,0,0x10000,0x58,{}},{b.handle,0,0,0,0x20000,0x5c,{}}};
	ExecBuffer exec{uintptr_t(objects),2,0,8,0,0,1,uintptr_t(&signal),0xc1801,ctx.id,0};
	// Index 1 is out of range for a single explicit RCS0 slot, even
	// though it means I915_EXEC_RENDER on a legacy context.
	exec.context=single.id;
	assert(run(Exec,exec)==B_BAD_VALUE && !submitted);
	Pair dropSingle{single.id,0};
	assert(run(ContextDestroy,dropSingle)==B_OK);
	exec.context=ctx.id;
	for (unsigned index:{2u,3u,32u,63u}) {
		exec.flags=0xc1800u+index;
		assert(run(Exec,exec)==B_BAD_VALUE && !submitted);
	}
	exec.flags=0xc1801;
	objects[1].va=gtt.value-4096;
	assert(run(Exec,exec)==B_BAD_VALUE);
	objects[1].va=objects[0].va;
	assert(run(Exec,exec)==B_BAD_VALUE);
	objects[1].va=0x20000;
	exec.flags|=1u<<9;
	assert(run(Exec,exec)==B_BAD_VALUE);
	exec.flags^=1u<<9;
	signal.flags=1;
	assert(run(Exec,exec)==B_BUSY && !submitted);
	signal.flags=2;
	Pair readBusy{a.handle,0},writeBusy{b.handle,0};
	Timeout waitObject{a.handle,1,0};
	assert(run(GemWait,waitObject)==B_BAD_VALUE);
	waitObject.flags=0;
	assert(run(GemWait,waitObject)==B_OK);
	assert(run(GemBusy,readBusy)==B_OK && !readBusy.flags);
	// Optional replay of the actual XREQ/XFENCE metadata produced by the
	// CPU-only Iris reference. No trace command bytes are used: the same
	// two inert BOs and memory-only fixture provider are retained. The
	// real file code must link each retired dependency before forwarding
	// the request. This does not grant the backing/command/session profile.
	if (captured) {
		lastShared=refuseAt ? refuseAt:35;
		badShared=refuseAt!=0;
		Context writer{0,1,uintptr_t(ex)};
		assert(run(ContextExt,writer)==B_OK && writer.id!=ctx.id);
		Pair ids[64]{};
		for (auto& f:ids) assert(run(SyncCreate,f)==B_OK);
		provider.releaseCompleted=[](void*,const Ticket& ticket) {
			return renderSpace.releaseGeneration(ticket);
		};
		for (unsigned seq=1;seq<=35;++seq) {
			unsigned context=0,bytes=0,flags=0,count=0;
			assert(scanf("%u %u %u %u",&context,&bytes,&flags,&count)==4);
			assert((context==1 || context==2) && bytes && bytes<=4096 && bytes%8==0
				&& (flags==0xc1800 || flags==0xc1801) && count && count<=4);
			Pair waits[4]{};
			for (unsigned i=0;i<count;++i) {
				unsigned id=0,kind=0;
				assert(scanf("%u %u",&id,&kind)==2 && id && id<64 && (kind==1 || kind==2));
				waits[i]={ids[id].id,kind};
			}
			exec.context=context==2 ? ctx.id:writer.id;
			exec.flags=flags;
			exec.bytes=bytes;
			exec.fencePtr=uintptr_t(waits);
			exec.fences=count;
			if (seq==refuseAt) {
				if (resetWait) {
					SyncArray one{uintptr_t(&waits[1].id),1,0};
					assert(run(Reset,one)==B_OK && run(Signal,one)==B_OK);
				} else if (rebindPeer) {
					Param peer{context==2 ? writer.id:ctx.id,0,9,global.value};
					assert(run(SetParam,peer)==B_OK);
					peer.value=vm.id;
					assert(run(SetParam,peer)==B_OK);
				}
				assert(run(Exec,exec)==B_NOT_SUPPORTED && submitted==seq-1);
				assert(run(Query,receipt)==B_OK && receipt.completed==seq-1);
				break;
			}
			assert(run(Exec,exec)==B_OK && submitted==seq);
			if (seq==6) {
				// An in-flight file cannot be returned as if its completion
				// had been observed, even with a valid dependency chain.
				assert(NativeRcsFile::release(file)==B_BUSY && file && renderSpace.image());
			}
			complete=true;
			assert(run(Query,receipt)==B_OK && receipt.completed==seq);
		}
		assert(submitted==(refuseAt ? refuseAt-1:35));
		if (!refuseAt) { unsigned trailing; assert(scanf("%u",&trailing)==EOF); }
		assert(NativeRcsFile::release(file)==B_OK && !file && !renderSpace.image());
		for (auto* ptr:areas) assert(!ptr);
		printf("CAPTURED_FILE_METADATA=PASS requests=%u refusal=%u MODEL_RETIREMENT=1 "
			"COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN\n",submitted,refuseAt);
		return 0;
	}
	// Reproduce signals for two render/compute pairs. A shared reader
	// can use the fourth cookie only with all three retired dependencies.
	for (int scenario=0;scenario<8;++scenario) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			readerCase=scenario;
			Context writer{0,1,uintptr_t(ex)};
			assert(run(ContextExt,writer)==B_OK && writer.id!=ctx.id);
			Pair ids[6]{};
			for (auto& f:ids) assert(run(SyncCreate,f)==B_OK);
			const unsigned order[]={3,4,0,1};
			for (unsigned j=0;j<4;++j) {
				signal={ids[order[j]].id,2};
				exec.context=j<2 ? ctx.id:writer.id;
				exec.flags=0xc1800u+(j&1);
				assert(run(Exec,exec)==B_OK);
				complete=true;
				assert(run(Query,receipt)==B_OK && receipt.completed==j+1);
			}
			exec.context=ctx.id;
			Pair waits[]={{ids[5].id,2},{ids[0].id,1},{ids[1].id,1},{ids[3].id,1}};
			exec.flags=0xc1800u;
			exec.fencePtr=uintptr_t(waits);
			exec.fences=4;
			if (scenario>=1 && scenario<=3) {
				SyncArray one{uintptr_t(&waits[scenario].id),1,0};
				assert(run(Reset,one)==B_OK && run(Signal,one)==B_OK);
			} else if (scenario==4) waits[3].id=ids[4].id;
			else if (scenario==5) { waits[2].id=ids[0].id; waits[1].id=ids[1].id; }
			else if (scenario==6) exec.fences=3;
			else if (scenario==7) waits[0].id=ids[2].id, waits[3].id=ids[4].id;
			assert(run(Exec,exec)==B_NOT_SUPPORTED && submitted==4);
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
	puts("PASS Iris shared reader three retired waits, seven invalid dependencies, GPU=NOT_RUN");
	// All eight server16 captures from Iris #35 use these signal IDs,
	// rebased below to our file's syncobj allocation. Exercise the file
	// logic with unrelated retirement cookies and a memory-only provider.
	// Neither the provider nor a matched fence authorizes new commands.
	const unsigned endings[]={5,6,7,34,35,36};
	unsigned negatives=0;
	for (unsigned end:endings) for (int scenario=0;scenario<=14;++scenario) {
		if ((end==36)!=(scenario==14) || (scenario==9 && end!=5)) continue;
		if (scenario) ++negatives;
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			lastShared=end;
			badShared=scenario!=0;
			Context writer{0,1,uintptr_t(ex)};
			assert(run(ContextExt,writer)==B_OK && writer.id!=ctx.id);
			Pair ids[42]{};
			for (auto& f:ids) assert(run(SyncCreate,f)==B_OK);
			const auto emitted=[&](unsigned seq) {
				const unsigned start[]={0,5,6,2,3,8,10};
				return ids[seq<7 ? start[seq]:seq+5].id;
			};
			for (unsigned j=1;j<=4;++j) {
				signal={emitted(j),2};
				exec.flags=0xc1800u+unsigned(!(j&1));
				exec.context=(j<=2 || scenario==9) ? ctx.id:writer.id;
				assert(run(Exec,exec)==B_OK);
				complete=true;
				assert(run(Query,receipt)==B_OK && receipt.completed==j);
			}
			for (unsigned j=5;j<=end;++j) {
				const bool reader=j&1;
				Pair waits[]={{emitted(j),2},{emitted(j==5 ? 3:j-1),1},
					{emitted(reader ? 4:2),1},{emitted(j<7 ? (j==5 ? 1:3):j-2),1}};
				exec.flags=0xc1800u;
				exec.context=reader ? ctx.id:writer.id;
				exec.fencePtr=uintptr_t(waits);
				exec.fences=4;
				if (j==end && scenario>=1 && scenario<=3) {
					SyncArray one{uintptr_t(&waits[scenario].id),1,0};
					assert(run(Reset,one)==B_OK && run(Signal,one)==B_OK);
				} else if (j==end && scenario==4) waits[3].id=emitted(reader ? 2:4);
				else if (j==end && scenario==5) {
					const auto first=waits[1]; waits[1]=waits[2]; waits[2]=first;
				} else if (j==end && scenario==6) exec.fences=3;
				else if (j==end && scenario==7) waits[0].id=ids[4].id;
				else if (j==end && scenario==8) exec.context=reader ? writer.id:ctx.id;
				else if (j==end && scenario==10) {
					uint32_t own=emitted(reader ? 2:4);
					SyncArray one{uintptr_t(&own),1,0};
					assert(run(Reset,one)==B_OK && run(Signal,one)==B_OK);
				} else if (j==end && scenario==11) {
					Param bind{reader ? writer.id:ctx.id,0,9,global.value};
					assert(run(SetParam,bind)==B_OK);
					bind.value=vm.id;
					assert(run(SetParam,bind)==B_OK);
				} else if (j==end && scenario==12) {
					Pair peer{reader ? writer.id:ctx.id,0};
					assert(run(ContextDestroy,peer)==B_OK);
				} else if (j==end && scenario==13) {
					Pair own{emitted(reader ? 2:4),0};
					assert(run(SyncDestroy,own)==B_OK);
				}
				if (j==end && scenario) {
					assert(run(Exec,exec)==B_NOT_SUPPORTED && submitted==j-1);
					break;
				}
				assert(run(Exec,exec)==B_OK);
				complete=true;
				assert(run(Query,receipt)==B_OK && receipt.completed==j);
			}
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
	printf("PASS Iris shared two contexts 35 submits, three ordered waits, %u invalid sequences, GPU=NOT_RUN\n",
		negatives);
	n150_gl::RcsFrames frames;
	assert(frames.begin(receipt));
	for (unsigned i=1;i<=32;++i) {
		exec.context=i<=4 ? ctx.id:(i&1) ? legacy.id:ctx.id;
		exec.flags=i<=4 ? 0xc1800u+unsigned(!(i&1)):(i%4==2) ? 0xc1800:0xc1801;
		assert(run(Exec,exec)==B_OK);
		assert(run(GemBusy,readBusy)==B_OK && readBusy.flags==0x10000);
		assert(run(GemBusy,writeBusy)==B_OK && writeBusy.flags==0x10001);
		waitObject.relativeNs=0;
		assert(run(GemWait,waitObject)==-ETIME && !limit);
		waitObject.relativeNs=80;
		if (i==1) {
			assert(run(GemWait,waitObject)==B_NOT_SUPPORTED);
			provider.clockNs=[](void*) { return now; };
		}
		assert(run(GemWait,waitObject)==-ETIME && waitObject.relativeNs==30 && limit==now+30);
		waitObject.relativeNs=INT64_MAX;
		assert(run(GemWait,waitObject)==-ETIME && limit==INT64_MAX);
		waitObject.relativeNs=-1;
		assert(run(GemWait,waitObject)==-ETIME && limit==INT64_MAX);
		assert(run(Query,receipt)==B_OK && receipt.submitted==i && receipt.completed==i-1);
		assert(run(Wait,w)==-ETIME && NativeRcsFile::release(file)==B_BUSY);
		assert(run(Exec,exec)==B_BUSY && run(Write,t)==B_BUSY);
		// _iris_batch_flush starts the next batch before the old one
		// has signaled. Active BOs must still remain unavailable.
		if (i==1) {
			const auto closing=fork();
			assert(closing>=0);
			if (!closing) {
				finishOnWait=true;
				provider.releaseCompleted=[](void*,const Ticket& t) {
					static unsigned count=0;
					assert(t.generation==7 && t.sequence==1 && t.cookie==1);
					return ++count==2 && renderSpace.releaseGeneration(t);
				};
				assert(NativeRcsFile::release(file)==B_BUSY && file && limit==INT64_MAX);
				assert(!renderSpace.image() && areas[0] && areas[1]);
				assert(run(Query,receipt)==B_NOT_ALLOWED);
				assert(NativeRcsFile::release(file)==B_OK && !file && !areas[0] && !areas[1]);
				assert(NativeRcsFile::release(other)==B_OK && !other);
				_exit(0);
			}
			int drained=0;
			assert(waitpid(closing,&drained,0)==closing && WIFEXITED(drained) && !WEXITSTATUS(drained));
			const auto serial=fork();
			assert(serial>=0);
			if (!serial) {
				finishOnWait=true;
				exec.flags=0xc1801;
				assert(run(Exec,exec)==B_OK && submitted==2 && limit==INT64_MAX);
				assert(run(Query,receipt)==B_OK && receipt.completed==1 && receipt.submitted==2);
				assert(run(Wait,w)==-ETIME);
				complete=true;
				assert(run(Wait,w)==B_OK && run(Query,receipt)==B_OK && receipt.completed==2);
				assert(NativeRcsFile::release(file)==B_OK);
				_exit(0);
			}
			int code=0;
			assert(waitpid(serial,&code,0)==serial && WIFEXITED(code) && !WEXITSTATUS(code));
			Gem next{4096,0,0};
			assert(run(Create,next)==B_OK && next.handle>b.handle);
			Offset off{next.handle,0,0,2,0};
			assert(run(MmapOffset,off)==B_OK);
			CpuMap nextView{off.offset,next.size,1,0,0};
			Pair nextCache{next.handle,1};
			Domain nextDomain{next.handle,1,0};
			Transfer x{next.handle,0,0,4,uintptr_t(&word)};
			assert(run(Map,nextView)==B_OK && nextView.address==uintptr_t(areas[2]));
			assert(run(SetCaching,nextCache)==B_OK && run(SetDomain,nextDomain)==B_OK);
			assert(run(Write,x)==B_OK && *static_cast<uint32_t*>(areas[2])==word);
			assert(run(Unmap,nextView.address)==B_OK);
			Pair nextClose{next.handle,0};
			assert(run(Close,nextClose)==B_OK && !areas[2]);
			CpuMap activeView{o.offset,a.size,1,0,0};
			assert(run(Map,activeView)==B_BUSY && run(Read,t)==B_BUSY);
			assert(run(SetCaching,cache)==B_BUSY && run(SetDomain,dom)==B_BUSY);
			assert(run(GemBusy,readBusy)==B_OK && readBusy.flags==0x10000);
		}
		assert(NativeRcsFile::control(other,&provider,19,9,Query,&receipt,0)==B_OK);
		assert(receipt.openGeneration==9 && !receipt.submitted && !receipt.completed);
		complete=true;
		if (i==32) {
			for (unsigned caseNo=0;caseNo<2;++caseNo) {
				const auto branch=fork();
				assert(branch>=0);
				if (!branch) {
					complete=false;
					if (!caseNo) {
						resetActive=true;
						assert(run(Stats,stats)==B_OK && stats.counters.active);
						assert(NativeRcsFile::release(file)==B_BUSY);
						_exit(0);
					}
					const Pair saved=fence;
					assert(run(SyncDestroy,fence)==B_OK);
					fence={};
					assert(run(SyncCreate,fence)==B_OK && fence.id!=saved.id);
					Pair early{a.handle,0};
					assert(run(Close,early)==B_OK && run(Close,early)==B_BAD_VALUE);
					assert(run(GemBusy,readBusy)==B_BAD_VALUE && areas[0]);
					Offset dead{a.handle,0,0,2,0};
					assert(run(MmapOffset,dead)==B_BAD_VALUE && run(Read,t)==B_BAD_VALUE);
					assert(run(Advise,advice)==B_BAD_VALUE && run(SetCaching,cache)==B_BAD_VALUE);
					complete=true;
					waitObject={b.handle,0,100};
					assert(run(GemWait,waitObject)==B_OK && waitObject.relativeNs==50);
					assert(!areas[0] && run(Wait,w)==-ETIME);
					assert(NativeRcsFile::release(file)==B_OK);
					_exit(0);
				}
				int rc=0;
				assert(waitpid(branch,&rc,0)==branch && WIFEXITED(rc) && !WEXITSTATUS(rc));
			}
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				stale=true;
				assert(run(Wait,w)==B_BAD_DATA && NativeRcsFile::release(file)==B_BUSY);
				_exit(0);
			}
			int st=0;
			assert(waitpid(child,&st,0)==child && WIFEXITED(st) && !WEXITSTATUS(st));
		}
		assert(run(Wait,w)==B_OK && run(Query,receipt)==B_OK && receipt.completed==i);
		assert(run(GemBusy,writeBusy)==B_OK && !writeBusy.flags);
		assert(frames.accept(receipt));
		assert(!renderSpace.image() && *static_cast<const uint64_t*>(areas[1])==i);
	}
	assert(frames.end() && frames.frames()==32);
	SyncArray reset{uintptr_t(&fence.id),1,0};
	assert(run(Reset,reset)==B_OK && run(Signal,reset)==B_OK && run(Wait,w)==B_OK);
	assert(run(Reset,reset)==B_OK && run(Wait,w)==-ETIME && run(SyncDestroy,fence)==B_OK);
	Pair close{a.handle,0},destroy{ctx.id,0};
	assert(run(Close,close)==B_OK && run(Close,close)==B_BAD_VALUE);
	assert(run(ContextDestroy,destroy)==B_OK && run(VmDestroy,vm)==B_OK);
	assert(run(ContextDestroy,legacy)==B_OK && run(VmDestroy,reserved)==B_NOT_ALLOWED);
	assert(run(GetParam,global)==B_OK && global.value==reserved.id);
	deny=true;
	assert(run(Query,receipt)==B_NOT_ALLOWED);
	assert(NativeRcsFile::release(file)==B_OK && NativeRcsFile::release(other)==B_OK);
	for (auto* ptr:areas) assert(!ptr);
	printf("PASS RCS file %zu bytes off stack, device, topology, 39-bit VM, legacy Iris, RCS0 selectors and context chain, GEM, CPU map, EXECBUFFER2, syncobj, GEM_WAIT, BUSY, timestamp, reset, next-batch GEM while pending, deferred close, bounded drain, release retry, 32 modeled receipts, 2 opens, cross-team refusal, stale retained, GPU=NOT_RUN\n",sizeof(NativeRcsFile));
}
