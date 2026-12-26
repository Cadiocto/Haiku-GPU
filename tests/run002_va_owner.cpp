// SPDX-License-Identifier: MIT
// Kernel service, untrusted ticket copies, no GPU access.
#include <cassert>
#include <cstdio>
#include <thread>
#include <sys/wait.h>
#include <unistd.h>
#include "N150GateCore.h"
using namespace n150_gate;
static uint64_t image[128*512]={};
static int ids;
static uint64_t initial=100,afterClose=100;
static bool closed;
static uint64_t clockNow() { return closed ? afterClose:initial; }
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
	closed=true;
	return 0;
}

// Each independent cold boot consumes the one-shot allocation, regardless
// of the return code. Check deadline arithmetic before permitting any attach.
static void checkBoundaries(uint64_t token,uint64_t epoch)
{
	constexpr uint64_t edge=INT64_MAX;
	struct Sample { uint64_t start,last,until; uint32_t remaining; bool mapped; };
	constexpr Sample cases[]={
		{100,100,400100,400000,true},
		{100,400099,400100,1,true},
		{100,400100,400100,0,true},
		{100,400101,400100,0,true},
		{100,99,400100,0,true},
		{0,100,400000,0,false},
		{100,100,400101,0,false},
		{edge-400000,edge-1,edge,1,true},
		{edge-399999,edge,edge+1,0,false},
		{edge-100,edge-1,0,0,false}};
	for (const auto& s:cases) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			initial=s.start;
			afterClose=s.last;
			n150_va_ticket t{},again{};
			assert(sGgttService.allocate(epoch,s.until,&t)==bool(s.remaining));
			assert(!sGgttService.allocate(epoch,s.until,&again));
			assert(closed==s.mapped && ids==int(s.mapped));
			assert(t.status==(s.remaining ? N150_VA_ISSUED:N150_VA_BUDGET));
			assert(t.remainingUs==s.remaining && bool(t.serial)==bool(s.remaining));
			assert(!leave(token,false));
			if (s.remaining) {
				assert(finish(token)==N150_GATE_BUSY);
				assert(controlGgtt(&t,N150_VA_RETURN));
			}
			assert(!controlGgtt(&t,N150_VA_RETURN) && !finish(token));
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	puts("PASS TL08 10 grant boundaries, exact remainder, signed limit, one return without attach");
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
    const auto reserve=[&](uint64_t e,uint64_t base,uint32_t mask) {
        return sGgttService.takeover(e,base,192,back.aperture,
            {0x7c000000,64u<<20},{0,bytes},mask);
    };
    assert(!reserve(epoch+1,bar,23) && !reserve(epoch,bar+4096,23) && !reserve(epoch,bar,3));
    assert(!sGgttService.takeover(epoch,bar,128,back.aperture,{0x7c000000,64u<<20},{0,bytes},23));
    assert(!sGgttService.takeover(epoch,bar,192,back.aperture,{0x7d000000,64u<<20},{0,bytes},23));
    assert(!sGgttService.takeover(epoch,bar,192,back.aperture,{0x7c000000,64u<<20},{4096,bytes},23));
    assert(!sGgttService.takeover(epoch,bar,192,{pa,128u<<20},{0x7c000000,64u<<20},{0,bytes},23));
    assert(reserve(epoch,bar,23) && !reserve(epoch,bar,23));
	checkBoundaries(token,epoch);
	n150_va_ticket t{},other{};
	assert(allocateGgtt(epoch,200,&t) && t.index==8 && t.eligible==511);
	assert(t.remainingUs==100 && sGgttService.version==4);
	assert(!allocateGgtt(epoch,200,&other) && !allocateGgtt(epoch+1,200,&other));
	void* cpu=nullptr;
	assert(!permitGgtt(epoch,0x90808000) && mapGgtt(epoch,0x90808000,&cpu)<0);
	assert(!controlGgtt(&t,N150_VA_CLAIM));
	for (int i=0;i<18;++i) {
		auto bad=t;
		if (i<7) bad.slots[i]=511;
		else if (i==7) ++bad.serial;
		else if (i==8) ++bad.epoch;
		else if (i==9) ++bad.index;
		else if (i==10) bad.eligible=6;
		else if (i==11) ++bad.remainingUs;
		else if (i==12) bad.remainingUs=0;
		else if (i==13) bad.remainingUs=UINT32_MAX;
		else if (i==14) ++bad.inventory;
		else if (i==15) ++bad.original[6];
        else if (i==16) ++bad.scan.present;
        else bad.status=N150_VA_BUDGET;
		assert(attachGgtt(&bad,&cpu)<0 && !cpu && !controlGgtt(&bad,N150_VA_RETURN));
		assert(ids==1);
	}
	const auto id=attachGgtt(&t,&cpu);
	assert(id==4 && cpu==image && !canRemoveVa() && !canClone(id));
	assert(attachGgtt(&t,&cpu)<0 && !cpu && !controlGgtt(&t,N150_VA_HOLDS));
	assert(controlGgtt(&t,N150_VA_CLAIM) && !controlGgtt(&t,N150_VA_CLAIM));
	assert(controlGgtt(&t,N150_VA_HOLDS) && !controlGgtt(&t,N150_VA_RETURN));
	auto stale=t;
	--stale.remainingUs;
	assert(!controlGgtt(&stale,N150_VA_HOLDS));
	assert(!leave(token,false) && finish(token)==N150_GATE_BUSY);
	emergency();
	assert(!controlGgtt(&t,N150_VA_HOLDS) && enter(token,false)!=0);
	assert(!enter(token,true) && controlGgtt(&t,N150_VA_HOLDS));
	auto wrong=t;
	++wrong.serial;
	assert(detachGgtt(&wrong,id)<0 && detachGgtt(&stale,id)<0 && detachGgtt(&t,id+1)<0);
	assert(!detachGgtt(&t,id) && detachGgtt(&t,id)<0);
	assert(!controlGgtt(&t,N150_VA_RETURN) && !leave(token,true));
	assert(finish(token)==N150_GATE_BUSY && !controlGgtt(&wrong,N150_VA_RETURN));
	assert(!controlGgtt(&stale,N150_VA_RETURN));
	assert(controlGgtt(&t,N150_VA_RETURN) && !controlGgtt(&t,N150_VA_RETURN));
	assert(finish(token)==N150_GATE_RETURNED_REVOKED);
	assert(!controlGgtt(&t,N150_VA_RETURN) && !observePhysical(0x90808000,4096));
	puts("PASS TL06 direct grant, malformed roles and generations, close thread, revocation and single return");
}
