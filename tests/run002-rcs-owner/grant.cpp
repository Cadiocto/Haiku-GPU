// SPDX-License-Identifier: MIT
// Actual gate code with a host RAM GGTT, no page-table access on a GPU.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
#include <initializer_list>
#include "N150RcsGateCore.h"

using namespace n150_gate;
void exerciseDesktop(n150_rcs_grant&,const n150_va_ticket&,uint64_t*,const uint64_t*);
static uint64_t image[128*512]={};
static int ids;
static uint64_t now=100;
static int32_t openPage(uint64_t pa,void** out)
{
	assert(pa==0x90808000 && !canRemoveVa() && !observePhysical(pa,4096));
	*out=image;
	return ++ids+2;
}
static int32_t removePage(int32_t id)
{
	assert(canRemoveVa());
	removedGgttArea(id);
	return 0;
}

int main(int argc,char**)
{
	constexpr uint64_t pa=0xa0000000,bytes=4800*1920,bar=0x90000000,epoch=71;
	uint64_t token=0;
	n150_gate_backing back{1,{{0x7c800000,bytes}},{pa,0x10000000}};
	assert(init(pa,bytes));
	inheritGop(pa,bytes);
	assert(mapped(true,1) && mapped(false,2));
	assert(!acquire(101,epoch,pa,bytes,1,2,&back,&token));
	assert(!confirm(token,&back) && bindGgtt(epoch,bar,192));
	assert(!enter(token,false));
	hostGgttPage=openPage;
	hostClock=[] {return now;};
	hostDrop=removePage;
	assert(takeoverGgtt(epoch,bar,192,back.aperture,{0x7c000000,64u<<20},{0,bytes},23));
	for (unsigned i=7;i<511;++i) image[i]=1; // no usable page
	const uint64_t inactive=argc>1 ? UINT64_C(0x8000000000034000):0;
	image[205]=image[278]=inactive;
	for (unsigned i=495;i<=510;++i) image[i]=inactive ? inactive+i*4096:0;
	image[100]=2; // local memory, even without P
	image[101]=0x7c800000; // GOP backing
	image[102]=0x7c001000; // stolen
	image[511]=inactive;
	n150_va_ticket b{};
	assert(allocateGgtt(epoch,200,&b) && b.index==8);
	n150_rcs_ticket t{};
	auto& gate=sRcsGrant;
	assert(!gate.claim(epoch,200,&t));
	void* cpu=nullptr;
	const auto id=attachGgtt(&b,&cpu);
	assert(id==4 && ids==2 && cpu==image);
	assert(controlGgtt(&b,N150_VA_CLAIM));
	assert(!gate.claim(epoch,200,&t));
	assert(!leave(token,false));
	assert(!present(101,epoch,token,2));
	assert(!gate.claim(epoch,200,&t)); // no pin
	assert(!enter(token,false));
	assert(!gate.claim(epoch,200,&t)); // BCS not yet installed
	for (unsigned j=0;j<7;++j) image[b.slots[j]]=0x1000001+j*4096;
	assert(!gate.claim(epoch,100,&t) && !gate.claim(epoch+1,200,&t));
	assert(!gate.claim(epoch,400101,&t));
	image[495]^=0x1000;
	assert(!gate.claim(epoch,200,&t)); // occupied metadata change
	image[495]^=0x1000;
	assert(!enter(token,false));
	assert(!gate.claim(epoch,200,&t) && !leave(token,false));
	uint64_t baseline[512];
	memcpy(baseline,image,sizeof(baseline));
	assert(gate.claim(epoch,200,&t) && t.serial && t.index==8);
	assert(t.slots[0]==205 && t.slots[1]==278 && t.slots[2]==495 && t.slots[17]==510);
	assert(!controlGgtt(&b,N150_VA_HOLDS) && !controlGgtt(&b,N150_VA_NEIGHBOURS));
	uint64_t value=0;
	n150_rcs_ticket other{};
	assert(!gate.claim(epoch,200,&other) && ids==2);
	for (unsigned k=0;k<22;++k) {
		auto bad=t;
		if (k<18) bad.slots[k]^=1;
		else if (k==18) ++bad.reserved;
		else if (k==19) ++bad.index;
		else if (k==20) ++bad.serial;
		else ++bad.epoch;
		assert(!gate.holds(&bad,false) && !gate.holds(&bad,true));
		assert(!gate.load(&bad,205,&value,false) && !gate.store(&bad,205,0x2000001));
		assert(!gate.sync(&bad,true) && !gate.release(&bad));
	}
	for (unsigned i=0;i<512;++i) {
		assert(gate.load(&t,i,&value,false) && value==baseline[i]);
		bool selected=false;
		for (auto j:t.slots) selected|=i==j;
		if (!selected) assert(!gate.store(&t,i,0x2000001));
	}
	assert(!gate.store(&t,512,0x2000001) && !gate.load(&t,512,&value,false));
	for (auto invalid:{UINT64_C(0),UINT64_C(1),kHostLimit+1,UINT64_C(0x2000003),UINT64_C(0x7c800001),image[0]})
		assert(!gate.store(&t,205,invalid));
	assert(gate.store(&t,205,0x2000001));
	assert(!gate.store(&t,278,0x2000001) && !gate.store(&t,205,0x2001001));
	for (unsigned i=1;i<18;++i) assert(gate.store(&t,t.slots[i],0x2000001+4096*i));
	assert(gate.sync(&t,false) && !gate.release(&t));
	for (unsigned index:{0u,121u,205u,511u}) {
		image[index]^=0x1000;
		assert(!gate.sync(&t,false) && !gate.release(&t));
		assert(!gate.store(&t,278,0));
		image[index]^=0x1000;
	}
	assert(gate.sync(&t,false));
	for (int i=17;i>=0;--i) {
		assert(gate.store(&t,t.slots[i],0));
		assert(!gate.holds(&t,false) && gate.holds(&t,true));
		assert(!gate.store(&t,t.slots[i],0x2000001+4096*i));
	}
	assert(!memcmp(baseline,image,sizeof(baseline)) && gate.sync(&t,true));
	assert(gate.release(&t) && !gate.release(&t));
	assert(controlGgtt(&b,N150_VA_HOLDS) && controlGgtt(&b,N150_VA_NEIGHBOURS));
	exerciseDesktop(gate,b,image,baseline);
	const auto stale=t;
	for (unsigned i=0;i<4096;++i) {
		const auto previous=t.serial;
		assert(gate.claim(epoch,200,&t) && t.serial>previous && !gate.holds(&stale,true));
		assert(gate.release(&t));
	}
	assert(gate.claim(epoch,200,&t) && gate.store(&t,205,0x2000001));
	assert(!leave(token,false));
	assert(!gate.holds(&t,true) && !gate.release(&t));
	assert(finish(token)==N150_GATE_BUSY);
	emergency();
	assert(!enter(token,true) && !gate.holds(&t,false) && gate.holds(&t,true));
	assert(detachGgtt(&b,id)<0 && !gate.store(&t,278,0x2001001));
	assert(gate.store(&t,205,0) && gate.sync(&t,true) && gate.release(&t));
	for (unsigned j=0;j<7;++j) image[b.slots[j]]=b.original[j];
	assert(!detachGgtt(&b,id) && !leave(token,true) && controlGgtt(&b,N150_VA_RETURN));
	assert(finish(token)==N150_GATE_RETURNED_REVOKED && ids==2);
	puts("PASS desktop gate BCS7/RCS18 exclusive, one UC writer, 22 corrupt grants, "
		"494 excluded slots, 4 drifts, 4096 reopens, revocation and exact return, GPU=NOT_RUN");
}
