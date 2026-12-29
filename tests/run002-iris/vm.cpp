// SPDX-License-Identifier: MIT
// RAM-only sparse PPGTT and isolated GEM staging. No command execution.
#include "NativeRcsIrisVm.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace n150_copy;
using namespace n150_copy::rcs_file;
namespace {
constexpr unsigned n=640;
alignas(4096) uint64_t tables[n][512],inputs[514][512],outputs[512][512];
alignas(4096) uint64_t commands[2][512],state[512][512],results[512][512];
constexpr uint64_t pt=0x1000000,ro=0x2000000,rw=0x3000000;
constexpr DmaRange deny{0,0x1000000};
RcsIrisPool pool{{tables[0],{pt,sizeof(tables)}},{inputs[0],{ro,sizeof(inputs)}},
	{outputs[0],{rw,sizeof(outputs)}},&deny,1,3};
Binding objects[]{
	{1,sizeof(commands),0x3ffff000,false,commands},
	{3,sizeof(results),kVaLimit-sizeof(results),true,results},
	{2,sizeof(state),0x400001000,false,state}};
Job job{7,11,2,1,0,64,3,objects};
NativeRcsIrisVm vm;
uint64_t walk(uint64_t va) {
	auto at=vm.root();
	for (unsigned shift=39;shift>=12;shift-=9) {
		assert(at>=pt && at<pt+vm.tables()*4096 && !(at&4095));
		const auto pte=tables[(at-pt)/4096][(va>>shift)&511];
		if (shift==12) return pte;
		assert((pte&4095)==3);
		at=pte&~UINT64_C(4095);
	}
	assert(false);
	return 0;
}
}
int main()
{
	memset(tables,0xa5,sizeof(tables));
	memset(inputs,0x35,sizeof(inputs));
	memset(outputs,0x5c,sizeof(outputs));
	// All these rejections precede the first DMA image write.
	for (unsigned i=0;i<18;++i) {
		auto bad=job;
		Binding b[3];
		memcpy(b,objects,sizeof(b));
		bad.objects=b;
		auto arena=pool;
		const DmaRange overlap{rw+4096,4096};
		switch (i) {
			case 0: bad.sequence=0; break;
			case 1: bad.generation=0; break;
			case 2: bad.count=257; break;
			case 3: bad.bytes=9; break;
			case 4: bad.bytes=12288; break;
			case 5: b[0].writable=true; break;
			case 6: b[1].gpuVa+=4096; break;
			case 7: b[2].gpuVa=b[0].gpuVa+4096; break;
			case 8: b[2].storage=inputs; break;
			case 9: b[2].storage=results; break;
			case 10: arena.outputs.device.start=ro; break;
			case 11: arena.outputs.cpu=inputs[0]; break;
			case 12: arena.inputs.device.bytes-=4096; break;
			case 13: arena.tables.device.bytes=8*4096; break;
			case 14: arena.pat=4; break;
			case 15: arena.denied=&overlap; break;
			case 16: b[2].handle=b[1].handle; break;
			case 17: bad.slot=2; break;
		}
		assert(!vm.snapshot(bad,arena) && !vm.image() && !vm.root() && !vm.cancel());
		assert(tables[0][0]==UINT64_C(0xa5a5a5a5a5a5a5a5)
			&& inputs[0][0]==UINT64_C(0x3535353535353535)
			&& outputs[0][0]==UINT64_C(0x5c5c5c5c5c5c5c5c));
	}
	commands[0][0]=42;
	state[0][0]=43;
	results[0][0]=44;
	assert(vm.snapshot(job,pool) && vm.intact() && vm.root()==pt);
	assert(vm.inputs()==sizeof(inputs) && vm.outputs()==sizeof(outputs));
	assert(vm.tables()==15 && !vm.snapshot(job,pool));
	assert(vm.image()->objects!=objects && vm.image()->objects[0].storage==inputs);
	assert(vm.input(objects[0].gpuVa,job.bytes)==inputs);
	assert(!vm.input(objects[0].gpuVa+sizeof(commands)-1,2));
	assert(vm.input(objects[0].gpuVa+4096,4096)==inputs[1]);
	assert(vm.writable(objects[1].gpuVa,objects[1].bytes));
	assert(!vm.writable(objects[0].gpuVa,4) && !vm.input(objects[1].gpuVa,4));
	assert(!vm.writable(kVaLimit-4,8) && !vm.input(UINT64_MAX,8) && !vm.input(0,0));
	commands[0][0]=777;
	assert(inputs[0][0]==42 && inputs[2][0]==43 && outputs[0][0]==44);
	for (unsigned i=0;i<514;++i) {
		const auto address=i<2 ? objects[0].gpuVa+i*4096:objects[2].gpuVa+(i-2)*4096;
		assert(walk(address)==leafEntry(ro+i*4096,3,false));
	}
	for (unsigned i=0;i<512;++i)
		assert(walk(objects[1].gpuVa+i*4096)==leafEntry(rw+i*4096,3,true));
	for (auto& b:objects) assert(walk(b.gpuVa-4096)==leafEntry(pt+5*4096,3,false));
	assert(walk(0)==leafEntry(pt+5*4096,3,false));
	const Ticket ticket{7,11,101};
	assert(!vm.bind({8,11,101}) && !vm.bind({7,12,101}) && !vm.bind({7,11,0}));
	for (unsigned i=0;i<vm.tables();++i) {
		tables[i][511]^=2;
		assert(!vm.intact() && !vm.bind(ticket));
		tables[i][511]^=2;
	}
	assert(vm.bind(ticket) && !vm.cancel() && !vm.bind(ticket));
	assert(!vm.releaseGeneration(ticket));
	assert(!vm.input(objects[0].gpuVa,job.bytes) && !vm.writable(objects[1].gpuVa,4));
	outputs[0][0]=45;
	assert(!vm.restore({7,11,102}) && !vm.restore({7,12,101}) && !vm.restore({8,11,101}));
	tables[0][0]^=4096;
	assert(!vm.restore(ticket) && results[0][0]==44);
	tables[0][0]^=4096;
	assert(vm.restore(ticket) && !vm.restore(ticket) && !vm.image());
	assert(!vm.snapshot(job,pool));
	assert(results[0][0]==45 && commands[0][0]==777 && state[0][0]==43);
	// 256 separate BOs, each touching both sides of a different
	// gigabyte boundary. Exercise all 512 low PDP entries.
	static Binding many[256]{};
	for (unsigned i=0;i<256;++i)
		many[i]={i+1,8192,(uint64_t(2*i+1)<<30)-4096,false,state[2*i]};
	const Job spread{7,12,2,1,0,64,256,many};
	assert(!vm.snapshot(spread,pool)); // 1030 page tables required
	alignas(4096) static uint64_t extended[1030][512];
	pool.tables={extended[0],{pt,sizeof(extended)}};
	assert(vm.snapshot(spread,pool) && vm.tables()==1030 && vm.intact());
	assert(vm.cancel() && !vm.image() && !vm.intact());
	assert(!vm.releaseGeneration({7,12,101}) && !vm.releaseGeneration({7,11,102})
		&& !vm.releaseGeneration({8,11,101}));
	auto next=job;
	next.generation=8;
	next.sequence=1;
	assert(!vm.snapshot(next,pool));
	assert(vm.releaseGeneration(ticket) && !vm.releaseGeneration(ticket));
	assert(!vm.snapshot(job,pool) && !vm.snapshot(spread,pool));
	next.sequence=2;
	assert(!vm.snapshot(next,pool));
	next.sequence=1;
	assert(vm.snapshot(next,pool) && vm.bind({8,1,101}));
	assert(!vm.restore(ticket) && vm.restore({8,1,101}) && vm.releaseGeneration({8,1,101}));
	assert(!vm.snapshot(next,pool));
	puts("PASS Iris VM snapshots, fresh serial, stale ticket and replay refused, 39-bit sparse walk, 1026 PTEs, 18 refusals, 15 table drifts, 256 BOs across 512 GiB, RAM only GPU=NOT_RUN");
}
