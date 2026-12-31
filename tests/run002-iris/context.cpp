// SPDX-License-Identifier: MIT
// Cold context construction only. Addresses reflect the two TL18-CROSS
// requests, payloads are synthetic. No submission and no GPU register IO.
#include "NativeRcsIrisBacking.h"
#include <sys/wait.h>
#include <unistd.h>
#include "NativeRcsIrisVm.h"
#include "rcs/RcsContext.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <cstring>

using namespace n150_copy;
using namespace n150_copy::rcs_file;
namespace {
constexpr RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
constexpr GgttSpan ring{0x10000,4096},ctx{0x20000,65536};
alignas(4096) uint64_t global[kRcsGlobalPages][512],tables[128][512],data[1024][512],
	result[128][512],file[1024][512];
DmaPage pages[kRcsGlobalPages]{};
constexpr uint64_t root=UINT64_C(0x2311100000);
constexpr DmaRange denied{0,0x100000};
RcsIrisPool pool{{tables[0],{root,sizeof(tables)}},{data[0],{root+0x200000,sizeof(data)}},
	{result[0],{root+0x800000,sizeof(result)}},&denied,1,3};
NativeRcsIrisVm vm;
static void identifier(void* where,unsigned extra=0)
{
	auto* p=static_cast<uint8_t*>(where);
	memset(p,0,4096);
	uint64_t magic[]={UINT64_C(0xffeeddccbbaa9988),UINT64_C(0x7766554433221100),
		UINT64_C(0xffeeddccbbaa9988),UINT64_C(0x7766554433221100)};
	memcpy(p,magic,sizeof(magic));
	constexpr char tag[]="Iris 25.3.6 build git-236dab66a3";
	const uint32_t len=8+sizeof(tag)+extra;
	const uint32_t header[]={2,len},meta[]={3,16,14,0,1,8};
	memcpy(p+32,header,sizeof(header));
	memcpy(p+40,tag,sizeof(tag));
	memset(p+40+sizeof(tag)-1,'x',extra);
	memcpy(p+32+len,meta,sizeof(meta));
}
// Isolated Mesa no-op reference. Reconstruct the decoded words and the
// bounded indirect metadata only, without an executable shader.
static unsigned starts[64];
static uint32_t* page(const Binding* objects,uint64_t va,unsigned size)
{
	for (unsigned i=1;i<9;++i) {
		const auto& b=objects[i];
		if (va>=b.gpuVa && va+size<=b.gpuVa+b.bytes && !b.writable)
			return static_cast<uint32_t*>(const_cast<void*>(b.storage))+(va-b.gpuVa)/4;
	}
	assert(false);
	return nullptr;
}
static void unpack(char* p,uint32_t* q,unsigned count)
{
	for (unsigned i=0;i<count;++i) {
		char* end=nullptr;
		const auto v=strtoull(p,&end,0);
		assert(end!=p && v<=UINT32_MAX);
		q[i]=uint32_t(v);
		p=end;
	}
	assert(!strcmp(p,"\n"));
}
static __attribute__((noinline)) unsigned frame(uint32_t* batch,unsigned slot,unsigned bytes,
	const Binding* objects)
{
	FILE* input=fopen("tests/run002-iris/cold-layout.txt","r");
	assert(input);
	char line[512];
	unsigned pending=0,states=0;
	unsigned index=2,length=0,n=0,expected=0;
	while (fgets(line,sizeof(line),input)) {
		if (!strncmp(line,"BATCH ",6)) {
			assert(sscanf(line,"BATCH %u %u",&index,&length)==2);
			if (index==slot) assert(length==bytes);
			continue;
		}
		if (index!=slot) continue;
		if (!strncmp(line,"OPERANDS ",9)) {
			int at=0;
			unsigned pos;
			assert(sscanf(line,"OPERANDS %u%n",&pos,&at)==1 && n && pending && starts[n-1]*4==pos);
			unpack(line+at,batch+pos/4+1,pending);
			pending=0;
			continue;
		}
		if (!strncmp(line,"STATE ",6)) {
			unsigned long long va;
			int at=0;
			char role[32];
			assert(sscanf(line,"STATE %31s %llx%n",role,&va,&at)==2);
			const unsigned words=!strcmp(role,"IDD") || !strcmp(role,"BT_PREFIX") ? 8:16;
			unpack(line+at,page(objects,va,4*words),words);
			++states;
			continue;
		}
		if (strncmp(line,"INST ",5)) continue;
		assert(!pending);
		unsigned pos,words,header,flags,mode,lo,hi;
		unsigned long long addr;
		char name[64];
		const int fields=sscanf(line,"INST %u %u %x %63s %x %llx %x %x %x",
			&pos,&words,&header,name,&mode,&addr,&flags,&lo,&hi);
		assert(n<64 && pos==expected && words && words<32 && pos+4*words<=bytes);
		starts[n++]=pos/4;
		expected+=4*words;
		auto* q=batch+pos/4;
		q[0]=header;
		if (!strcmp(name,"PIPE_CONTROL")) {
			assert(fields==9 && words==6 && ((flags>>14)&3)==mode);
			q[1]=flags;
			q[2]=uint32_t(addr);
			q[3]=uint32_t(addr>>32);
			q[4]=lo;
			q[5]=hi;
		} else { assert(fields==4); pending=words-1; }
	}
	assert(!ferror(input) && !fclose(input) && !pending && states==(slot?4:0));
	assert(n==(slot?35:26) && bytes-expected==(slot?4:0));
	return n;
}
void run(unsigned slot,bool current) {
	static RcsIrisStep prior{};
	// Deliberately non-executable sentinel for the owner comparison only.
	static uint8_t expected[65536]={0x5a};
	const RcsIrisProgram approved{expected,sizeof(expected)};
	Binding objs[]={{8,131072,0x7effddc000,false,file[0]},
		{3,4096,0x7effdff000,true,file[32]},
		{1,2097152,0x7effe00000,false,file[33]},
		{7,4096,0x7effdfe000,true,file[545]},
		{5,524288,0x13f780000,false,file[546]},
		{14,16384,0x7effd96000,true,file[674]},
		{6,65536,0x1ff7ef000,false,file[678]},
		{13,65536,0xfffef000,false,file[694]},
		{15,65536,0x27fff0000,false,file[710]}};
	if (slot) {
		objs[0]={10,131072,0x7effdbb000,false,file[0]};
		objs[3]={9,4096,0x7effddb000,true,file[545]};
	}
	const unsigned gen=current?8:7;
	const unsigned bytes=slot?(current?768:744):448;
	const unsigned finish=slot?(current?736:712):420;
	auto& fine=result[slot && current?5:1][0];
	const uint64_t fence=objs[3].gpuVa;
	if (slot && current) {
		// Different positions of the shared state and fine-fence in the pinned CPU profile.
		auto a=objs[2],b=objs[3];
		for (unsigned i=4;i<9;++i) objs[i-2]=objs[i];
		objs[7]=a;
		objs[8]=b;
	}
	const Job job{gen,1+slot,21,3,0,bytes,slot?9u:4u,objs,slot};
	const Ticket t{gen,job.sequence,201+slot};
	memset(global,0x5a,sizeof(global));
	memset(file[0],0,4096);
	identifier(file[32]);
	auto* batch=reinterpret_cast<uint32_t*>(file[0]);
	auto* tail=batch+finish/4;
	const auto pipe=[&](unsigned pos,uint32_t flags,uint64_t address,uint32_t seq=0) {
		const uint32_t packet[]={0x7a000004,flags,uint32_t(address),uint32_t(address>>32),seq,0};
		memcpy(batch+pos/4,packet,sizeof(packet));
	};
	const uint64_t scratch=objs[1].gpuVa+128;
	const auto count=current ? frame(batch,slot,bytes,objs):0u;
	if (!current) {
		if (slot) {
			pipe(64,0x107021,scratch);
			pipe(452,0x40104020,scratch);
		} else pipe(40,0x107021,scratch);
		pipe(finish,slot?0x4020:0x10007021,fence,1);
		tail[6]=0x05000000;
	} else assert(tail[2]==uint32_t(fence) && tail[4]==1);
	file[545][0]=0;
	const bool compute=current && slot;
	if (compute) {
		auto* input=reinterpret_cast<uint32_t*>(file[674]);
		for (unsigned i=0;i<3072;++i) input[i]=i+0x10000;
		memcpy(file[694],expected,sizeof(expected));
	}
	if (current) {
		auto wrong=job;
		wrong.slot^=1;
		static RcsIrisContext crossed[2];
		assert(vm.snapshot(wrong,pool));
		assert(!crossed[slot].stage(profile,ring,ctx,pages,vm,t) && vm.cancel());
	}
	objs[1].writable=false;
	assert(vm.snapshot(job,pool));
	static RcsIrisContext readOnly;
	assert(!readOnly.stage(profile,ring,ctx,pages,vm,t) && vm.cancel());
	objs[1].writable=true;
	assert(vm.snapshot(job,pool));
	RcsIrisContext image;
	assert(!image.stage(profile,ring,ctx,pages,vm,{gen+1,t.sequence,t.cookie}));
	assert(!image.stage(profile,ring,ctx,pages,vm,{gen,t.sequence+1,t.cookie}));
	assert(!image.stage(profile,ring,ctx,pages,vm,{gen,t.sequence,0}));
	assert(!image.stage(profile,ring,{ring.offset,ctx.bytes},pages,vm,t));
	const auto saved=pages[16];
	const DmaPage collisions[]={{tables[120],saved.dma},{data[1023],saved.dma},
		{result[127],saved.dma},{file[32],saved.dma},{file[0],saved.dma},
		{saved.cpu,root},{saved.cpu,pool.inputs.device.start},
		{saved.cpu,pool.outputs.device.start+127*4096},pages[1]};
	for (auto bad:collisions) {
		pages[16]=bad;
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
	}
	pages[16]=saved;
	assert(global[0][0]==UINT64_C(0x5a5a5a5a5a5a5a5a));
	// Require the exact final command in a private writable object.
	auto* copied=reinterpret_cast<uint32_t*>(data[0])+finish/4;
	for (unsigned i=0;i<count;++i) {
		auto& header=reinterpret_cast<uint32_t*>(data[0])[starts[i]];
		const auto savedHeader=header;
		header=0x18800101; // second-level batch
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
		header=savedHeader;
	}
	if (current) {
		// Mutate every operand, including all register pairs, primary
		// controls and the complete walker. Check before staging.
		auto* commands=reinterpret_cast<uint32_t*>(data[0]);
		for (unsigned i=0;i<finish/4;++i) {
			commands[i]^=1;
			assert(!image.stage(profile,ring,ctx,pages,vm,t));
			commands[i]^=1;
		}
	}
	if (compute) {
		auto* words=reinterpret_cast<uint32_t*>(data[0]);
		assert(words[428/4+1]==0x40103021);
		for (auto stale : {0x40100020u,0x40101021u}) {
			words[428/4+1]=stale;
			assert(!image.stage(profile,ring,ctx,pages,vm,t));
		}
		words[428/4+1]=0x40103021;
		// Reproduce #8's mismatched AUX after correcting only the flush.
		words[476/4+1]=words[488/4+2]=0x42c8;
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
		words[476/4+1]=words[488/4+2]=0x4208;
		for (unsigned i=476/4;i<504/4;++i) for (unsigned bit=0;bit<32;++bit) {
			words[i]^=1u<<bit;
			assert(!image.stage(profile,ring,ctx,pages,vm,t));
			words[i]^=1u<<bit;
		}
		const auto drift=[&](uint64_t va,unsigned n) {
			auto* data=page(vm.image()->objects,va,n*4);
			for (unsigned i=0;i<n;++i) {
				data[i]^=1;
				assert(!image.stage(profile,ring,ctx,pages,vm,t));
				data[i]^=1;
			}
		};
		drift(0x27fff0040,16);
		drift(0x27fff0080,8);
		drift(0x13f780100,1);
		drift(0x1ff7ef040,16);
	}
	const unsigned first=slot?64:40;
	auto* wa=reinterpret_cast<uint32_t*>(data[0])+first/4;
	const uint32_t edits[]={1,1u<<24,32,128,1,1};
	for (unsigned i=0;i<6;++i) {
		wa[i]^=edits[i];
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
		wa[i]^=edits[i];
	}
	auto* magic=reinterpret_cast<uint8_t*>(result[0]);
	for (unsigned i:{0u,31u,32u,36u,37u,40u,51u,72u,73u,77u,89u,93u,99u}) {
		magic[i]^=1;
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
		magic[i]^=1;
	}
	// The driver identifier length determines the scratch offset.
	identifier(result[0],64);
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	for (unsigned i=0;i<finish/4;++i)
		if ((batch[i]&~0x600u)==0x7a000004 && (batch[i+1]&0x4000)) reinterpret_cast<uint32_t*>(data[0])[i+2]+=64;
	static RcsIrisContext longerPool[4];
	auto& longer=longerPool[2*unsigned(current)+slot];
	assert(longer.stage(profile,ring,ctx,pages,vm,t) && longer.intact(vm,t));
	identifier(result[0]);
	memcpy(data[0],file[0],4096);
	const uint32_t bits[]{1,1u<<24,4,128,1,1,1};
	for (unsigned i=0;i<7;++i) {
		copied[i]^=bits[i];
		assert(!image.stage(profile,ring,ctx,pages,vm,t));
		copied[i]^=bits[i];
	}
	// Exercise all bits in both terminal header words, including
	// indexed stores and different post-sync operations.
	for (unsigned word=0;word<2;++word) for (unsigned bit=0;bit<32;++bit) {
		const auto toggle=uint32_t(1)<<bit;
		// Field positions checked against the pinned gen120.xml.
		const bool allowed=!current && (word==0 ? (bit==9 || bit==10) :
			(bit<=5 || bit==7 || (bit>=9 && bit<=13) || bit==17 || bit==20
				|| bit==26 || (bit>=28 && bit<=30)));
		const auto trial=[&]() __attribute__((noinline)) {
			RcsIrisContext alt;
			assert(alt.stage(profile,ring,ctx,pages,vm,t)==allowed);
			if (allowed) assert(alt.intact(vm,t));
		};
		copied[word]^=toggle;
		trial();
		copied[word]^=toggle;
	}
	copied[2]=uint32_t(objs[0].gpuVa);
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	copied[2]=tail[2];
	fine=1;
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	fine=0;
	static RcsIrisContext obsoletePool[4];
	auto& obsolete=obsoletePool[2*unsigned(current)+slot];
	assert(obsolete.stage(profile,ring,ctx,pages,vm,t));
	assert(obsolete.intact(vm,t) && vm.cancel() && vm.snapshot(job,pool));
	assert(!obsolete.intact(vm,t));
	assert(image.stage(profile,ring,ctx,pages,vm,t));
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	assert(image.intact(vm,t) && !image.ringIntact(vm,t));
	static RcsIrisStep step;
	const auto code=compute ? approved:RcsIrisProgram{};
	if (current) {
		assert(image.controlStep(vm,t,prior,code,step));
		auto* aux=page(vm.image()->objects,0x7effe00000,2097152);
		for (unsigned pos:{0u,4095u,524287u}) {
			aux[pos]=1;
			assert(!image.controlStep(vm,t,prior,code,step));
			aux[pos]=0;
		}
		if (compute) {
			assert(!image.controlStep(vm,t,{},approved,step));
			assert(!image.controlStep(vm,t,prior,{},step));
			for (unsigned i=0;i<11;++i) {
				auto bad=prior;
				switch (i) {
					case 0: ++bad.generation; break;
					case 1: ++bad.sequence; break;
					case 2: bad.cookie=t.cookie; break;
					case 3: ++bad.context; break;
					case 4: ++bad.vm; break;
					case 5: ++bad.root; break;
					case 6: ++bad.aux; break;
					case 7: ++bad.auxBo; break;
					case 8: ++bad.scratch; break;
					case 9: ++bad.scratchBo; break;
					case 10: bad.fineBo=9; break;
				}
				assert(!image.controlStep(vm,t,bad,approved,step));
			}
			auto* bytes=reinterpret_cast<uint8_t*>(page(vm.image()->objects,0xfffef000,65536));
			for (unsigned pos:{0u,63u,64u,4096u,65535u}) {
				bytes[pos]^=1;
				assert(!image.controlStep(vm,t,prior,approved,step));
				bytes[pos]^=1;
			}
			assert(!image.controlStep(vm,t,prior,{bytes,65536},step));
			assert(!image.controlStep(vm,t,prior,{reinterpret_cast<uint8_t*>(file[694]),65536},step));
			assert(!image.controlStep(vm,t,prior,{expected,65535},step));
		}
	}
	assert(!image.intact(vm,{gen,t.sequence,t.cookie+1}));
	assert(!validateRcsRing(pages[0]));
	const auto* cmds=reinterpret_cast<const uint32_t*>(global[0]);
	const auto* regs=reinterpret_cast<const uint32_t*>(global[2]);
	assert(cmds[1]==0x18800101 && cmds[2]==uint32_t(objs[0].gpuVa) && cmds[3]==0x7e);
	assert(regs[0x31]==uint32_t(root>>32) && regs[0x33]==uint32_t(root));
	assert(regs[7]==24 && regs[9]==ring.offset && regs[0x43]==profile.rpcs);
	for (auto& page:global) {
		page[511]^=1;
		assert(!image.intact(vm,t));
		page[511]^=1;
	}
	tables[0][0]^=4096;
	assert(!image.intact(vm,t));
	tables[0][0]^=4096;
	fine=2;
	assert(!image.intact(vm,t));
	fine=0;
	assert(image.intact(vm,t) && vm.bind(t) && !image.intact(vm,t));
	assert(!image.fineVisible(vm,t));
	fine=2;
	assert(!image.fineVisible(vm,t));
	fine=UINT64_C(0x100000001);
	assert(!image.fineVisible(vm,t));
	fine=1;
	if (compute) {
		auto* ssbo=reinterpret_cast<uint32_t*>(result[1]);
		assert(!image.fineVisible(vm,t)); // correct fence but no result
		ssbo[1535]^=0x9e3779b9;
		assert(image.fineVisible(vm,t));
		for (unsigned i=0;i<3072;++i) {
			ssbo[i]^=1;
			assert(!image.fineVisible(vm,t));
			ssbo[i]^=1;
		}
	}
	result[0][16]=1;
	assert(!image.fineVisible(vm,t));
	result[0][16]=0;
	assert(image.fineVisible(vm,t));
	copied[4]=2;
	assert(!image.fineVisible(vm,t));
	copied[4]=1;
	global[2][4]^=1; // hardware context is no longer immutable
	assert(image.ringIntact(vm,t) && !image.ringIntact(vm,{gen+1,t.sequence,t.cookie}));
	global[0][1]^=UINT64_C(1)<<32;
	assert(!image.ringIntact(vm,t) && !image.fineVisible(vm,t));
	global[0][1]^=UINT64_C(1)<<32;
	if (current) assert(image.controlStep(vm,t,prior,code,step));
	assert(image.ringIntact(vm,t) && vm.restore(t) && !image.ringIntact(vm,t));
	if (current) prior=step;
}
}
#include "pair.inc"
#include "repeat.inc"
#include "shared.inc"
#include "draw-init.inc"
#include "triangle.inc"
int main()
{
	for (unsigned i=0;i<kRcsGlobalPages;++i) pages[i]={global[i],0x1000000+8192*i};
	for (bool separate:{false,true}) for (bool texture:{false,true}) for (unsigned seed:{1u,17u}) {
		const auto child=fork();
		assert(child>=0);
		if (!child) { shared_test::useSeparate=separate; drawSetupPair(seed,texture); _exit(0); }
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
	puts("PASS Iris shared draw and texture, two contexts, 4x5 RAM jobs, GPU=NOT_RUN");
	puts("PASS Iris separate storage, 4x5 additional RAM jobs, 8 mixed readers refused, GPU=NOT_RUN");
	testTriangles();
	for (bool current:{false,true}) {
		run(0,current);
		run(1,current);
		assert(vm.releaseGeneration({current?8u:7u,2,202}));
	}
	const auto draw=fork();
	assert(draw>=0);
	if (!draw) {
		drawSetupPair();
		_exit(0);
	}
	int drawCode=0;
	assert(waitpid(draw,&drawCode,0)==draw && WIFEXITED(drawCode) && !WEXITSTATUS(drawCode));
	puts("PASS Iris draw initialization 448+360 bytes, 90 word changes and 5 role refusals, RAM only DRAW=NOT_RUN GPU=NOT_RUN");
	puts("PASS Iris render slot 0 request 3, 2464 bytes, 12 BOs, 1316 pages, 7 post-sync fields, refused before LOAD, GPU=NOT_RUN");
	const auto recorder=fork();
	assert(recorder>=0);
	if (!recorder) {
		trace::run();
		_exit(0);
	}
	int recording=0;
	assert(waitpid(recorder,&recording,0)==recorder && WIFEXITED(recording) && !WEXITSTATUS(recording));
	printf("PASS Iris repeat metadata, 5 snapshots, 3 standalone short batches refused, 138 word edits, "
		"39 data edits, 18 sync faults, %s, GPU=NOT_RUN\n",
		trace::captured?"40 complete shim inputs":"captured commands with synthetic objects");
	const auto chain=fork();
	assert(chain>=0);
	if (!chain) {
		trace::checkChain();
		_exit(0);
	}
	assert(waitpid(chain,&recording,0)==chain && WIFEXITED(recording) && !WEXITSTATUS(recording));
	puts("PASS Iris ioctl 2 opens, 10 RAM jobs, 6 expanded repeats, 24576 words, 324 PTEs, GPU=NOT_RUN");
	const auto fileChild=fork();
	assert(fileChild>=0);
	if (!fileChild) {
		win::client=win::use=true;
		checkBackingPair();
		_exit(0);
	}
	int status=0;
	assert(waitpid(fileChild,&status,0)==fileChild && WIFEXITED(status) && !WEXITSTATUS(status));
	puts("PASS Iris ioctl -> private desktop queue, 2 opens, 4 RAM jobs, 6144 words, 108 PTEs, GPU=NOT_RUN");
	// The initial pair is ordered. Subsequent requests encode the
	// physical RCS0 alias chosen by Iris, not a parity or size rule.
	assert(irisControlSlot(0,1) && irisControlSlot(1,2) && irisControlSlot(0,3));
	assert(irisControlSlot(1,3) && irisControlSlot(0,4) && irisControlSlot(1,4));
	assert(irisControlSlot(1,2046) && irisControlSlot(0,2046));
	assert(irisColdControlSlot(0,1) && irisColdControlSlot(1,2)
		&& irisColdControlSlot(1,3) && !irisColdControlSlot(0,3));
	assert(!irisControlSlot(1,1) && !irisControlSlot(1,0) && !irisControlSlot(0,2)
		&& !irisControlSlot(0,0) && !irisControlSlot(2,3) && !irisControlSlot(0,2047)
		&& !irisControlSlot(1,2047) && !irisControlSlot(1,UINT64_MAX));
	const auto repeat=fork();
	assert(repeat>=0);
	if (!repeat) {
		win::client=win::use=true;
		checkBackingPair(4);
		_exit(0);
	}
	assert(waitpid(repeat,&status,0)==repeat && WIFEXITED(status) && !WEXITSTATUS(status));
	puts("PASS Iris same context full-state repeats, 2 opens, 12 RAM jobs, 30720 words, 396 PTEs, GPU=NOT_RUN");
	const auto bootstrap=fork();
	assert(bootstrap>=0);
	if (!bootstrap) {
		win::use=true;
		const RcsParkReturn prior{epoch,1,8,0x300,0,0,1,win::serial};
		auto bad=prior;
		assert(!win::desktop.inheritIris(prior,epoch+1));
		bad.serial=UINT64_MAX-1;
		assert(!win::desktop.inheritIris(bad,epoch));
		bad=prior;
		bad.tag=2045;
		assert(!win::desktop.inheritIris(bad,epoch));
		bad=prior;
		bad.mi&=~0x100u;
		assert(!win::desktop.inheritIris(bad,epoch));
		assert(win::desktop.inheritIris(prior,epoch));
		assert(!win::desktop.inheritIris(prior,epoch));
		checkBackingPair(0,prior.tag);
		assert(!win::desktop.inheritIris(prior,epoch));
		_exit(0);
	}
	assert(waitpid(bootstrap,&status,0)==bootstrap && WIFEXITED(status) && !WEXITSTATUS(status));
	puts("PASS Iris after fixed draw, descriptor tags 2..5, epoch/STOP/exhaustion/replay refused, GPU=NOT_RUN");
	const auto desktopChild=fork();
	assert(desktopChild>=0);
	if (!desktopChild) {
		win::use=true;
		checkBackingPair();
		_exit(0);
	}
	int ret=0;
	assert(waitpid(desktopChild,&ret,0)==desktopChild && WIFEXITED(ret) && !WEXITSTATUS(ret));
	puts("PASS Iris desktop 34 pinned pages, 4 RAM jobs, 2 missing programs refused, 108 PTEs restored, GPU=NOT_RUN");
	const auto child=fork();
	assert(child>=0);
	if (!child) {
		execution=true;
		checkBackingPair();
		_exit(0);
	}
	int code=0;
	assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	puts("PASS Iris queue four RAM submissions, 55 retained faults, 12 refused, CSB STOP unbind, 6144 words, GPU=NOT_RUN");
	checkBackingPair();
	if (cpuResources.full) puts("PASS CPU Iris 26 full object inputs through file ioctls, seeds 0 and 65536, GPU=NOT_RUN");
	if (cpuResources.dir) puts("PASS CPU Iris independent program, both batches, 5 full immutable objects, GPU=NOT_RUN");
	puts("PASS render -> compute binding, 2 crossed slots, 11 predecessor changes, 6 AUX, 5 program drifts, aliases refused, CPU fixture");
	puts("PASS four cold Iris contexts 448/744 and 448/768, 61 XML instructions, 289 primary and 41 indirect word edits, 224 AUX bit edits, 3072 SSBO drifts, scratch roles, high PPGTT roots, 36 aliases, 68 drifts, stale replay, 256 final PIPE_CONTROL variants and retained ring, metadata only GPU=NOT_RUN");
}
