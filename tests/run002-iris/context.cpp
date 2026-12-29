// SPDX-License-Identifier: MIT
// Cold context construction only. Addresses reflect the two TL18-CROSS
// requests, payloads are synthetic. No submission and no GPU register IO.
#include "NativeRcsIrisVm.h"
#include "rcs/RcsContext.h"
#include <cassert>
#include <cstdio>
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
void run(unsigned slot) {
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
	const Job job{7,1+slot,21,3,0,slot?744u:448u,slot?9u:4u,objs,slot};
	const Ticket t{7,job.sequence,201+slot};
	memset(global,0x5a,sizeof(global));
	// End layout from 39.txt, two widths of alignment padding.
	auto* tail=reinterpret_cast<uint32_t*>(file[0])+(slot?712:420)/4;
	tail[0]=0x7a000004;
	tail[1]=slot?0x4020:0x10007021;
	tail[2]=uint32_t(objs[3].gpuVa);
	tail[3]=uint32_t(objs[3].gpuVa>>32);
	tail[4]=1;
	tail[5]=0;
	tail[6]=0x05000000;
	file[545][0]=0;
	assert(vm.snapshot(job,pool));
	RcsIrisContext image;
	assert(!image.stage(profile,ring,ctx,pages,vm,{8,t.sequence,t.cookie}));
	assert(!image.stage(profile,ring,ctx,pages,vm,{7,t.sequence+1,t.cookie}));
	assert(!image.stage(profile,ring,ctx,pages,vm,{7,t.sequence,0}));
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
	auto* copied=reinterpret_cast<uint32_t*>(data[0])+(slot?712:420)/4;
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
		const bool allowed=word==0 ? (bit==9 || bit==10) :
			(bit<=5 || bit==7 || (bit>=9 && bit<=13) || bit==17 || bit==20
				|| bit==26 || (bit>=28 && bit<=30));
		RcsIrisContext alt;
		copied[word]^=toggle;
		assert(alt.stage(profile,ring,ctx,pages,vm,t)==allowed);
		if (allowed) assert(alt.intact(vm,t));
		copied[word]^=toggle;
	}
	copied[2]=uint32_t(objs[0].gpuVa);
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	copied[2]=tail[2];
	result[1][0]=1;
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	result[1][0]=0;
	RcsIrisContext obsolete;
	assert(obsolete.stage(profile,ring,ctx,pages,vm,t));
	assert(obsolete.intact(vm,t) && vm.cancel() && vm.snapshot(job,pool));
	assert(!obsolete.intact(vm,t));
	assert(image.stage(profile,ring,ctx,pages,vm,t));
	assert(!image.stage(profile,ring,ctx,pages,vm,t));
	assert(image.intact(vm,t) && !image.ringIntact(vm,t));
	assert(!image.intact(vm,{7,t.sequence,t.cookie+1}));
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
	result[1][0]=2;
	assert(!image.intact(vm,t));
	result[1][0]=0;
	assert(image.intact(vm,t) && vm.bind(t) && !image.intact(vm,t));
	assert(!image.fineVisible(vm,t));
	result[1][0]=2;
	assert(!image.fineVisible(vm,t));
	result[1][0]=UINT64_C(0x100000001);
	assert(!image.fineVisible(vm,t));
	result[1][0]=1;
	assert(image.fineVisible(vm,t));
	copied[4]=2;
	assert(!image.fineVisible(vm,t));
	copied[4]=1;
	global[2][4]^=1; // hardware context is no longer immutable
	assert(image.ringIntact(vm,t) && !image.ringIntact(vm,{8,t.sequence,t.cookie}));
	global[0][1]^=UINT64_C(1)<<32;
	assert(!image.ringIntact(vm,t) && !image.fineVisible(vm,t));
	global[0][1]^=UINT64_C(1)<<32;
	assert(image.ringIntact(vm,t) && vm.restore(t) && !image.ringIntact(vm,t));
}
}
int main()
{
	for (unsigned i=0;i<kRcsGlobalPages;++i) pages[i]={global[i],0x1000000+8192*i};
	run(0);
	run(1);
	assert(vm.releaseGeneration({7,2,202}));
	puts("PASS two cold Iris contexts, high PPGTT roots and batch VAs, 18 aliases, 34 image drifts, stale replay, 128 final PIPE_CONTROL header variants and retained ring, metadata only GPU=NOT_RUN");
}
