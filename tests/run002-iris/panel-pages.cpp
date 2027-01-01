// SPDX-License-Identifier: MIT
// Per-request memory eligibility. Contents are distinct dummy bytes, never commands.
#include "NativeRcsIrisVm.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>

using namespace n150_copy;
using namespace n150_copy::rcs_file;
namespace {
constexpr unsigned block=4096;
alignas(block) uint64_t tables[NT][512],inputs[NI][512],outputs[NO][512];
alignas(block) uint8_t backing[(NI+NO)*block];
constexpr DmaRange deny{0,0x1000000};
RcsIrisPool pool{{tables[0],{0x1000000,sizeof(tables)}},{inputs[0],{0x2000000,sizeof(inputs)}},
	{outputs[0],{0x4000000,sizeof(outputs)}},&deny,1,3};
Binding objects[64];
NativeRcsIrisVm vm;
unsigned oldMisses=0,denied=0,highIn=0,highOut=0,highTables=0;

void refuse(const Job& j,unsigned nt,unsigned ni,unsigned no)
{
	auto shortPool=pool;
	shortPool.tables.device.bytes=nt*block;
	shortPool.inputs.device.bytes=ni*block;
	shortPool.outputs.device.bytes=no*block;
	tables[0][0]=inputs[0][0]=outputs[0][0]=0x1234;
	assert(!vm.snapshot(j,shortPool) && !vm.image());
	assert(tables[0][0]==0x1234 && inputs[0][0]==0x1234 && outputs[0][0]==0x1234);
	++denied;
}
void one(unsigned open,unsigned seq)
{
	unsigned generation,number,context,slot,bytes,count;
	assert(std::cin>>generation>>number>>context>>slot>>bytes>>count);
	assert(generation==open && number==seq && count && count<=64);
	unsigned used[2]{};
	for (unsigned i=0;i<count;++i) {
		uint32_t h,pages,write;
		uint64_t va;
		assert(std::cin>>h>>va>>pages>>write);
		const auto at=used[0]+used[1];
		assert(write<=1 && pages && pages<=NI+NO-at);
		auto* data=backing+block*at;
		memset(data,int(i+1),pages*block);
		objects[i]={h,pages*block,va,bool(write),data};
		used[write]+=pages;
	}
	assert(used[0]<=NI && used[1]<=NO);
	highIn=std::max(highIn,used[0]);
	highOut=std::max(highOut,used[1]);
	const Job j{generation,seq,context,1,0,bytes,count,objects,slot};
	if (used[0]>2048) {
		refuse(j,NT,2048,NO);
		++oldMisses;
	}
	refuse(j,NT,used[0]-1,NO);
	refuse(j,NT,NI,used[1]-1);
	assert(vm.snapshot(j,pool) && vm.intact() && vm.image());
	const auto nt=vm.tables();
	highTables=std::max(highTables,nt);
	for (unsigned i=0;i<count;++i) {
		const auto& a=objects[i];
		const auto& b=vm.image()->objects[i];
		assert(b.storage!=a.storage && b.bytes==a.bytes && b.writable==a.writable &&
			b.handle==a.handle && b.gpuVa==a.gpuVa && !memcmp(b.storage,a.storage,a.bytes));
	}
	memset(backing,0,block*(used[0]+used[1]));
	for (unsigned i=0;i<count;++i) {
		const auto* saved=static_cast<const uint8_t*>(vm.image()->objects[i].storage);
		assert(saved[0]==i+1 && saved[objects[i].bytes-1]==i+1);
	}
	assert(vm.intact() && vm.cancel() && !vm.image());
	refuse(j,nt-1,NI,NO);
}
}
int main()
{
	for (unsigned g=1;g<=2;++g)
		for (unsigned i=1;i<=39;++i) one(g,i);
	std::cin>>std::ws;
	assert(std::cin.eof() && highIn==4304 && highOut==2562 && highTables<=NT);
	assert(oldMisses==8 && denied==242);
	std::cout<<"IRIS_PANEL_POOL=PASS snapshots=78 old_refusals="<<oldMisses
		<<" boundary_refusals="<<denied-oldMisses<<" max_tables="<<highTables
		<<" max_inputs="<<highIn<<" max_outputs="<<highOut<<" bind=0 GPU=NOT_RUN\n";
}
