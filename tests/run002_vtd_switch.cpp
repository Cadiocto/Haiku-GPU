// SPDX-License-Identifier: MIT
// Synthetic register bus, real VtdRegisterLease. Never touches a device.
#include "../experiments/run002/VtdRegisterLease.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
using namespace n150_copy;

namespace {
constexpr uint64_t fw=0x100000, image=0x420000, other=0x670000;
constexpr uint32_t rtps=1U<<30, tes=1U<<31, wb=1U<<27;
constexpr uint64_t busy=UINT64_C(1)<<63;
constexpr uint32_t gcmd=24, gsts=28, rt=32, ccmd=40, fsts=52, pmen=100, tlb=0x108;
constexpr uint64_t e=71;
enum class Event { None, Root, Status, Capability, ECapability, Version, Protect,
	Fault, LostPark, LostOwner, LatePark };
const char* names[] = {"nominal","RTADDR","GSTS","CAP","ECAP","VER",
	"PMEN","FSTS","park","owner","late park"};
struct Bus {
	uint64_t root=fw, cap=(UINT64_C(3)<<54)|(UINT64_C(38)<<16)|(1<<9)|(1<<5);
	uint64_t ecap=0x1001, time=0, ctx=0, inv=0;
	uint32_t status=rtps, fault=0, pm=0, version=0x40;
	bool held=true, parked=true, injected=false;
	unsigned stores=0, cut=0;
	Event event=Event::None;
	void after()
	{
		++stores;
		if (stores!=cut || event==Event::None || event==Event::LatePark) return;
		injected=true;
		switch (event) {
			case Event::Root: root=other; break;
			case Event::Status: status^=tes; break;
			case Event::Capability: cap^=1; break;
			case Event::ECapability: ecap^=1; break;
			case Event::Version: version=0x50; break;
			case Event::Protect: pm=0x80000001; break;
			case Event::Fault: fault=1; break;
			case Event::LostPark: parked=false; break;
			case Event::LostOwner: held=false; break;
			default: assert(false);
		}
	}
	static Bus& get(void* p) { return *static_cast<Bus*>(p); }
	VtdRegisterIo io()
	{
		return {this,[](void* p,uint64_t epoch){return get(p).held && epoch==e;},
			[](void* p,uint64_t epoch){return get(p).parked && epoch==e;},
			[](void* p,uint32_t reg)->uint32_t{
				auto& b=get(p);
				if (reg==0) return b.version;
				if (reg==fsts) return b.fault;
				if (reg==pmen) return b.pm;
				assert(reg==gsts);
				if (b.stores==5 && b.cut==5 && b.event==Event::LatePark)
					{ b.parked=false; b.injected=true; }
				return b.status;
			},[](void* p,uint32_t reg)->uint64_t{
				auto& b=get(p);
				if (reg==8) return b.cap;
				if (reg==16) return b.ecap;
				if (reg==rt) return b.root;
				if (reg==ccmd) return b.ctx;
				assert(reg==tlb);
				if (b.stores==12 && b.cut==12 && b.event==Event::LatePark)
					{ b.parked=false; b.injected=true; }
				return b.inv;
			},[](void* p,uint32_t reg,uint32_t v){
				auto& b=get(p);
				assert(reg==gcmd && (v==0 || v==rtps || v==tes || v==wb));
				b.status=rtps|(v&tes); b.after(); return true;
			},[](void* p,uint32_t reg,uint64_t v){
				auto& b=get(p);
				switch (reg) {
					case rt: assert(v==fw || v==image); b.root=v; break;
					case ccmd: assert(v==(busy|(UINT64_C(1)<<61))); b.ctx=UINT64_C(1)<<59; break;
					case tlb: assert(v==(busy|(UINT64_C(1)<<60)|(UINT64_C(3)<<48)));
						b.inv=UINT64_C(1)<<57; break;
					default: assert(false);
				}
				b.after(); return true;
			},[](void* p){return ++get(p).time;},[](void*){}};
	}
};
unsigned cases=0, bad=0;
void test(bool ok,const char* name,unsigned cut,const Bus& b)
{
	++cases;
	if (!ok) {
		++bad;
		std::printf("FAIL %-12s point=%u writes=%u\n",name,cut,b.stores);
	}
}
void disturbance(Event event, unsigned cut,VtdAw aw)
{
	Bus b;
	if (aw==VtdAw::Four) b.cap^=UINT64_C(3)<<9;
	b.event=event; b.cut=cut;
	VtdRegisterLease l(b.io());
	assert(l.arm(e,39,2));
	const bool active=l.activate(image,aw);
	const bool accepted=cut<=5 ? active : (active && l.restore());
	// No command after a persistent discrepancy, including during return.
	// An uncertain write must prevent any retry/release in this epoch.
	const bool stopped=b.injected && !accepted && b.stores==cut
		&& l.state()==VtdRegisterLease::Quarantine && !l.release() && !l.restore()
		&& b.stores==cut;
	test(stopped,names[unsigned(event)],cut,b);
}
}
int main()
{
	for (auto version : {0x10u,0x40u,0x50u}) {
		for (unsigned flush=0;flush<2;++flush) {
			Bus b; b.version=version; b.cap|=flush<<4;
			VtdRegisterLease l(b.io());
			test(l.arm(e,39,2) && l.activate(image) && l.check(e) && l.restore()
				&& l.release() && b.root==fw && b.status==rtps && b.stores==12+2*flush,
				"nominal",version,b);
		}
	}
	for (unsigned i=0;i<5;++i) {
		Bus b;
		switch(i) {
			case 0: b.version=0x60; break;
			case 1: b.cap|=7; break; // reserved domain count
			case 2: b.pm=1; break; // PRS
			case 3: b.pm=1U<<31; break; // EPM
			case 4: b.pm=0x80000001; b.cap^=(3U<<5); break; // PHMR only
		}
		VtdRegisterLease l(b.io());
		test(!l.arm(e,39,2) && !b.stores && l.state()==VtdRegisterLease::Detached,
			"preflight",i,b);
	}
	for (const auto aw:{VtdAw::Three,VtdAw::Four}) {
		for (unsigned i=1;i<unsigned(Event::LatePark);++i)
			for (unsigned j=1;j<=12;++j) disturbance(Event(i),j,aw);
		disturbance(Event::LatePark,5,aw);
		disturbance(Event::LatePark,12,aw);
		Bus b;
		if (aw==VtdAw::Four) b.cap^=UINT64_C(3)<<9;
		const auto wrong=aw==VtdAw::Three ? VtdAw::Four:VtdAw::Three;
		VtdRegisterLease l(b.io());
		test(l.selectedWalk()==VtdAw::Invalid && l.arm(e,39,2) && l.selectedWalk()==aw
			&& !l.activate(image,wrong) && !l.activate(image,VtdAw::Invalid) && !b.stores
			&& l.state()==VtdRegisterLease::Armed && l.activate(image,aw)
			&& l.check(e) && l.restore() && l.release() && b.stores==12
			&& l.selectedWalk()==VtdAw::Invalid,"layout",unsigned(aw),b);
	}
	std::printf("VT-d synthetic transitions: %u/%u passed, %u failed\n",cases-bad,cases,bad);
	return bad ? 1:0;
}
