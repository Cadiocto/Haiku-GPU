// SPDX-License-Identifier: MIT
#include "../experiments/run002/VtdRegisterLease.h"
#include "../experiments/run002/VtdMapPlan.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
namespace {
constexpr uint64_t fw=0x100000, image=0x420000;
constexpr uint32_t rtps=1u<<30, tes=1u<<31;
constexpr uint32_t iotlb=0x108;
constexpr uint64_t busy=UINT64_C(1)<<63;
struct Fake {
	uint64_t root=fw, ctx=0, tlb=0, clock=0;
	uint64_t cap=UINT64_C(3)<<54 | UINT64_C(38)<<16 | 1<<9;
	uint32_t status=rtps, fault=0, count=0, fail=0, stall=0, wrong=0;
	bool owned=true,park=true;
	struct Store { uint32_t r; uint64_t v; };
	Store log[32]{};
};
Fake& get(void* p){return *static_cast<Fake*>(p);}
VtdRegisterIo stream(Fake& f) {
	return {&f,[](void* p,uint64_t e){return get(p).owned && e==71;},
		[](void* p,uint64_t){return get(p).park;},
		[](void* p,uint32_t reg)->uint32_t{
			auto& f=get(p);
			if (!reg) return 0x10;
			if (reg==28) return f.status;
			assert(reg==52);return f.fault;
		},[](void* p,uint32_t reg)->uint64_t{
			auto& f=get(p);
			switch(reg){
				case 8:return f.cap; case 16:return 0x1001; case 32:return f.root;
				case 40:return f.ctx; case iotlb:return f.tlb;
				default:assert(false);return 0;
			}
		},[](void* p,uint32_t reg,uint32_t val){
			auto& f=get(p);assert(reg==24 && f.count<32);
			f.log[f.count++]={reg,val};
			if (f.count==f.fail) return false;
			if (f.count!=f.stall) f.status=rtps|(val&tes);
			return true;
		},[](void* p,uint32_t reg,uint64_t val){
			auto& f=get(p);assert(f.count<32);
			f.log[f.count++]={reg,val};
			if (f.count==f.fail) return false;
			switch(reg){
				case 32: f.root=val; break;
				case 40: f.ctx=f.count==f.stall ? busy : (f.count==f.wrong ? 0 : UINT64_C(1)<<59); break;
				case iotlb: f.tlb=f.count==f.stall ? busy : (f.count==f.wrong ? 0 : UINT64_C(1)<<57); break;
				default: assert(false);
			}
			return true;
		},[](void* p){return ++get(p).clock;},[](void*){}};
}
}
int main()
{
	{
		Fake f; VtdRegisterLease l(stream(f));
		assert(l.arm(71,39,2) && l.check(71) && !f.count);
		assert(l.activate(image) && l.state()==VtdRegisterLease::Active && l.check(71));
		assert(f.count==5 && f.log[0].r==32 && f.log[0].v==image && f.log[1].v==rtps
			&& f.log[2].r==40 && f.log[3].r==iotlb && (f.log[3].v&(UINT64_C(3)<<48))
			&& f.log[4].v==tes);
		assert(!l.release() && f.count==5);
		assert(l.restore() && l.state()==VtdRegisterLease::Restored && f.root==fw && f.status==rtps);
		assert(l.check(71) && l.release() && l.state()==VtdRegisterLease::Detached);
	}
	for (unsigned j=1;j<=12;++j) {
		Fake f; f.fail=j; VtdRegisterLease l(stream(f)); assert(l.arm(71,39,2));
		if (j<=5) assert(!l.activate(image));
		else { assert(l.activate(image)); assert(!l.restore()); }
		assert(l.state()==VtdRegisterLease::Quarantine && !l.release());
	}
	{
		Fake f; f.park=false; VtdRegisterLease l(stream(f));
		// Read-only arming is possible before GT power is acquired. Only
		// the subsequent transition requires the actual requester park.
		assert(l.arm(71,39,2) && !l.activate(image) && !f.count);
		f.park=true;
		assert(l.activate(image) && l.restore() && l.release());
	}
	for (unsigned condition=0;condition<9;++condition) {
		Fake f; VtdRegisterLease l(stream(f));
		if (condition==0) f.status|=tes;
		if (condition==1) f.status|=1u<<26;
		if (condition==2) f.root|=1u<<10;
		if (condition==3) f.fault=1;
		if (condition==4) f.owned=false;
		if (condition==5) f.cap &= ~(UINT64_C(1)<<54);
		if (condition==6) f.ctx=busy;
		if (condition==7) f.cap=(f.cap&~(UINT64_C(15)<<34))|(UINT64_C(2)<<34);
		const unsigned hostBits=condition==8 ? 40 : 39;
		assert(!l.arm(71,hostBits,2) && !f.count);
	}
	for (unsigned condition=0;condition<6;++condition) {
		Fake f; VtdRegisterLease l(stream(f)); assert(l.arm(71,39,2));
		if (condition==0) f.stall=3;
		if (condition==1) f.stall=5;
		if (condition==2) f.wrong=4;
		if (condition<3) assert(!l.activate(image));
		else {
			assert(l.activate(image));
			if (condition==3) f.root=fw;
			if (condition==4) f.owned=false;
			if (condition==5) f.fault=1;
			assert(!l.check(71));
		}
		assert(!l.restore() && l.state()==VtdRegisterLease::Quarantine);
	}
	DmaRange protectedSpans[2]{};
	size_t tracked=0;
	assert(protectVtdRange(protectedSpans,tracked,{0x10000,0x5000},kVaLimit));
	assert(protectVtdRange(protectedSpans,tracked,{0x11000,0x1000},kVaLimit));
	assert(tracked==1 && protectedSpans[0].start==0x10000 && protectedSpans[0].bytes==0x5000);
	assert(protectVtdRange(protectedSpans,tracked,{0x90000,0x2000},kVaLimit));
	assert(!protectVtdRange(protectedSpans,tracked,{0xa0000,0x1000},kVaLimit) && tracked==2);
	VtdMapPlan p{};
	assert(preserveIdentity(p,{0x400000,68u<<20}));
	assert(preserveIdentity(p,{0x410000,4096}) && p.count==1);
	assert(preserveIdentity(p,{0x4800000,4096}) && p.count==1);
	assert(appendVtdPrivate(p,0x10000000,0x15550000000));
	assert(!appendVtdPrivate(p,0x410000,0x17000000));
	assert(!appendVtdPrivate(p,0x10001000,0x410000));
	assert(!appendVtdPrivate(p,0x10001000,0x15550000000));
	assert(vtdSlTableCount(p.maps,p.count,44)>0);
	puts("PASS: IGD-only register activation/drain/restore, foreign root/fault/epoch quarantine, contiguous RMRR and PA != IOVA");
}
