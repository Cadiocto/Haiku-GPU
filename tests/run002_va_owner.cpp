// SPDX-License-Identifier: MIT
// Kernel service, untrusted ticket copies, no GPU access.
#include <cassert>
#include <cstdio>
#include <thread>
#include "N150GateCore.h"
using namespace n150_gate;
static uint64_t image[128*512]={};
static int ids;
static uint64_t clockNow() { return 100; }
static int32_t openPage(uint64_t pa,void** out)
{
	assert(pa==0x90808000);
	assert(!canRemoveVa() && !observePhysical(pa,4096));
	*out=image;
	return ++ids+2;
}
static int32_t removePage(int32_t id)
{
	assert(canRemoveVa());
	std::thread other([] { assert(!canRemoveVa()); });
	other.join();
	removedGgttArea(id);
	return 0;
}
int main()
{
	constexpr uint64_t pa=0xa0000000, bytes=4800*1920, bar=0x90000000, epoch=71;
	uint64_t token=0;
	n150_gate_backing back{1,{{0x7c800000,bytes}},{pa,0x10000000}};
	assert(init(pa,bytes));
	inheritGop(pa,bytes);
	assert(mapped(true,1) && mapped(false,2));
	assert(!acquire(101,epoch,pa,bytes,1,2,&back,&token));
	assert(!confirm(token,&back) && bindGgtt(epoch,bar,192));
	assert(!observePhysical(0x9080e000,4096) && !observePhysical(0x9087e000,4096));
	assert(!enter(token,false));
	hostGgttPage=openPage;
	hostClock=clockNow;
	hostDrop=removePage;
	n150_va_ticket t{},other{};
	assert(allocateGgtt(epoch,200,&t) && t.index==8 && t.eligible==511);
	assert(t.remainingUs==100 && sGgttService.version==3);
	assert(!allocateGgtt(epoch,200,&other) && !allocateGgtt(epoch+1,200,&other));
	void* cpu=nullptr;
	assert(!permitGgtt(epoch,0x90808000) && mapGgtt(epoch,0x90808000,&cpu)<0);
	assert(!controlGgtt(&t,N150_VA_CLAIM));
	for (int i=0;i<12;++i) {
		auto bad=t;
		if (i<7) bad.slots[i]=511;
		else if (i==7) ++bad.serial;
		else if (i==8) ++bad.epoch;
		else if (i==9) ++bad.index;
		else if (i==10) bad.eligible=6;
		else ++bad.remainingUs;
		assert(attachGgtt(&bad,&cpu)<0 && !cpu && !controlGgtt(&bad,N150_VA_RETURN));
	}
	const auto id=attachGgtt(&t,&cpu);
	assert(id==4 && cpu==image && !canRemoveVa() && !canClone(id));
	assert(attachGgtt(&t,&cpu)<0 && !cpu && !controlGgtt(&t,N150_VA_HOLDS));
	assert(controlGgtt(&t,N150_VA_CLAIM) && !controlGgtt(&t,N150_VA_CLAIM));
	assert(controlGgtt(&t,N150_VA_HOLDS) && !controlGgtt(&t,N150_VA_RETURN));
	assert(!leave(token,false) && finish(token)==N150_GATE_BUSY);
	emergency();
	assert(!controlGgtt(&t,N150_VA_HOLDS) && enter(token,false)!=0);
	assert(!enter(token,true) && controlGgtt(&t,N150_VA_HOLDS));
	auto wrong=t;
	++wrong.serial;
	assert(detachGgtt(&wrong,id)<0 && detachGgtt(&t,id+1)<0);
	assert(!detachGgtt(&t,id) && detachGgtt(&t,id)<0);
	assert(!controlGgtt(&t,N150_VA_RETURN) && !leave(token,true));
	assert(finish(token)==N150_GATE_BUSY && !controlGgtt(&wrong,N150_VA_RETURN));
	assert(controlGgtt(&t,N150_VA_RETURN) && !controlGgtt(&t,N150_VA_RETURN));
	assert(finish(token)==N150_GATE_RETURNED_REVOKED);
	assert(!controlGgtt(&t,N150_VA_RETURN) && !observePhysical(0x90808000,4096));
	puts("PASS TL06 direct grant, malformed roles and generations, close thread, revocation and single return");
}
