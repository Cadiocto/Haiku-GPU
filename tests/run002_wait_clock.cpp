// SPDX-License-Identifier: MIT
// One serialized host fixture for the actual Forcewake, engine park and
// VT-d classes. Trigger faults on a simulated command, not on tick numbers.
#include <KernelExport.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeForcewake.h"
#include "NativeEnginePark.h"
#include "VtdRegisterLease.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace n150_copy;

bool gKernelShutdown=false;
namespace {
constexpr uint64_t bar=0x90000000,epoch=71;
constexpr uint64_t fw=0x100000,image=0x420000,busy=UINT64_C(1)<<63;
constexpr uint32_t rtps=1u<<30, tes=1u<<31, tlb=0x108;
constexpr uint32_t bases[]={0x22000,0x2000,0x1c0000,0x1d0000,0x1c8000};
enum Op { None, Gt, Render, Media, Stop, Root, Activate, Restore, Resume,
	SleepMedia, SleepRender, SleepGt };
enum Fault { Ok, JustInTime, Expired, Backward, Error, Frozen, Interrupt,
	Ambiguous, Gap, LateReady, Unavailable };
alignas(4096) uint32_t mmio[0x1d1000/4];
uint32_t& reg(uint32_t off) { assert(off<sizeof mmio && !(off&3)); return mmio[off/4]; }
struct Model {
	uint64_t time=100,root=fw,ctx=0,inv=0;
	uint32_t status=rtps;
	unsigned issued=0,atFault=0,maps=0,live=0,pauses=0;
	Op target=None;
	Fault fault=Ok;
	bool hit=false,afterGt=false,lateAck=false,failDelete=false;
	uint32_t* delayed=nullptr;
	uint32_t response=0;

	void event(Op op)
	{
		++issued;
		if (op==None || op!=target || hit) return;
		hit=true; atFault=issued;
		const unsigned limit=op==Gt || op==Render || op==SleepGt || op==SleepRender
			? 50000:20000;
		switch (fault) {
			case JustInTime: time+=limit-1; break;
			case Expired: time+=limit; break;
			case Backward: --time; break;
			case Error: time=UINT64_MAX; break;
			default: break;
		}
	}
	void respond(Op op,uint32_t& word,uint32_t value)
	{
		event(op);
		if (target==op && hit && fault==Frozen) return;
		if (target==op && hit && (fault==Interrupt || fault==Unavailable)) {
			if (fault==Unavailable) word=UINT32_MAX;
			delayed=&word; response=value; return;
		}
		word=value;
	}
	void service()
	{
		struct Request { uint32_t req,ack; Op on,off; };
		for (const Request r: {Request{0xa188,0x130044,Gt,SleepGt},
				{0xa278,0xd84,Render,SleepRender},{0xa540,0xd50,Media,SleepMedia},
				{0xa548,0xd58,None,None},{0xa560,0xd70,None,None}}) {
			auto& v=reg(r.req);
			if (!(v&0x10000)) continue;
			const bool set=v&1;
			v=0;
			respond(set?r.on:r.off,reg(r.ack),set);
		}
		for (const auto b:bases) {
			auto& v=reg(b+0x9c);
			if (v==UINT32_MAX || !(v&0x01000000)) continue;
			const bool set=v&0x100;
			v=set?0x200:0x300; // old mode until the change is acknowledged
			respond(b!=bases[0]?None:set?Stop:Resume,v,set?0x300:0x200);
		}
	}
	void pause()
	{
		assert(++pauses<20000); // test guard on a non-progressing clock
		if (delayed) { *delayed=response; delayed=nullptr; }
	}
} m;

bool owner(uint64_t e)
{
	m.service();
	if (m.lateAck) {
		// Interrupt between the initial poll timestamp and ACK/STOP read.
		m.time+=20000;
		m.lateAck=false;
	}
	return e==epoch;
}
unsigned samples,denySample,damageAt,damageValue;
bool power(void*,uint64_t e,DmaRange span)
{
	if (span.start!=bar || !owner(e)) return false;
	++samples;
	if (samples==damageAt) reg(samples==1 ? 0x130044 : 0xd84)=damageValue;
	return samples!=denySample;
}
VtdRegisterIo bus(NativeEnginePark& park)
{
	return {&park,
		[](void*,uint64_t e){return e==epoch;},
		[](void* p,uint64_t e){return e==epoch && static_cast<NativeEnginePark*>(p)->held(true);},
		[](void*,uint32_t at)->uint32_t {
			if (!at) {
				// Next VT-d boundary after RTADDR, before the next command.
				if (m.hit && m.fault==Gap && m.target==Root) m.time=99;
				return 0x10;
			}
			if (at==28) return m.status;
			assert(at==52); return 0;
		},[](void*,uint32_t at)->uint64_t {
			if (at==8) return UINT64_C(3)<<54 | UINT64_C(38)<<16 | 1<<9;
			if (at==16) return 0x1001;
			if (at==32) return m.root;
			if (at==40) {
				if (m.hit && m.fault==LateReady) m.time+=20000;
				if (m.hit && m.fault==Unavailable && !m.pauses) return UINT64_MAX;
				return m.ctx;
			}
			assert(at==tlb); return m.inv;
		},[](void*,uint32_t at,uint32_t value){
			assert(at==24); m.event(None);
			m.status=rtps|(value&tes); return true;
		},[](void*,uint32_t at,uint64_t value){
			if (at==32) { m.root=value; m.event(value==image?Root:None); }
			else if (at==40) {
				m.event(m.status&tes?Restore:Activate);
				m.ctx=m.hit && m.fault==Frozen ? busy : UINT64_C(1)<<59;
			} else {
				assert(at==tlb); m.event(None); m.inv=UINT64_C(1)<<57;
			}
			return !(m.hit && m.fault==Ambiguous);
		},[](void*){return m.time;},[](void*){m.pause();}};
}

struct Rig {
	NativeEnginePark park;
	NativeForcewake wake{NativePowerOwner{&park.clock(),power}};
	VtdRegisterLease dma{bus(park),&park.clock()};
	NativeScanoutInfo scan{};
	n150_platform_status detail{};
	Rig(Op op=None,Fault failure=Ok)
	{
		m=Model{};
		m.target=op; m.fault=failure;
		std::memset(mmio,0,sizeof mmio);
		reg(0x913c)=1; reg(0xc000)=1;
		for (const auto b:bases) { reg(b+0x29c)=8; reg(b+0x9c)=0x200; }
		scan.bar0={bar,kGen12BarBytes}; scan.pciIdentity=0x46d48086; scan.pciSubsystem=0x80391e50;
		assert(dma.arm(epoch,39,2));
	}
	bool acquire() { return wake.acquire(scan.bar0,epoch,{0x46d4,0,true})==B_OK; }
	bool begin() { return park.begin(scan,epoch,owner,detail); }
	bool release() { return wake.release(epoch,true)==B_OK; }
};
unsigned tests;
void scenario(Op op,Fault fault)
{
	++tests;
	Rig r(op,fault);
	const bool expect=fault==Ok || fault==JustInTime || fault==Interrupt;
	bool ok=r.acquire();
	if (ok) ok=r.begin();
	if (ok) ok=r.dma.activate(image);
	if (ok) ok=r.dma.restore();
	if (ok) ok=r.park.finish();
	if (ok) ok=r.release();
	assert((op==None || m.hit) && ok==expect);
	if (ok) {
		assert(!m.live && m.root==fw && m.status==rtps && r.dma.release());
		assert(!m.delayed && m.pauses==unsigned(fault==Interrupt));
		return;
	}
	assert(m.atFault && m.issued==m.atFault && m.live);
	if (fault==Unavailable) assert(!m.pauses);
	if (op==Gt || op==Render || op==SleepGt || op==SleepRender) {
		assert(r.wake.quarantined() && !r.release());
		if (fault==Frozen) assert(m.pauses==9999);
	} else if (op==Root || op==Activate || op==Restore) {
		assert(r.dma.state()==VtdRegisterLease::Quarantine && !r.dma.restore() && !r.dma.release());
		if (fault==Frozen) assert(m.pauses==2047);
	} else {
		// Gap before the second wake may unwind only if the previous
		// request can be released under a fresh monotonic observation.
		assert(r.park.attempted() && !r.park.finish());
		if (fault==Frozen) assert(m.pauses==3999);
	}
	assert(m.issued==m.atFault);
}
}
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
area_id map_physical_memory(const char*,uint64_t pa,size_t bytes,unsigned,unsigned,void** out)
{
	assert(pa>=bar && bytes==B_PAGE_SIZE && pa-bar<=sizeof mmio-B_PAGE_SIZE);
	if (m.hit && m.fault==Gap && m.target==Media && pa==bar+bases[3]) --m.time;
	*out=&reg(uint32_t(pa-bar));
	++m.live;
	return ++m.maps;
}
status_t delete_area(area_id id)
{
	assert(id>0 && m.live);
	if (m.failDelete) { m.failDelete=false; return B_BUSY; }
	--m.live;
	return B_OK;
}
int64_t system_time()
{
	m.service();
	const auto now=m.time;
	if (m.hit && m.fault==LateReady) m.lateAck=true;
	if (m.hit && m.fault==Gap && m.target==Gt && !m.afterGt) {
		m.afterGt=true; --m.time; // after ACK observation, before render request
	}
	return int64_t(now);
}
status_t snooze(int64_t) { m.pause(); return B_BUSY; } // no timer progress

int main()
{
	for (unsigned at=0;at<=3;++at) {
		Rig r;
		assert(r.acquire());
		denySample=at;
		samples=0;
		assert(!r.wake.held(epoch+1) && samples==0);
		assert(r.wake.held(epoch)==(at==0));
		assert(samples==(at ? at : 3));
		denySample=0;
		if (at) assert(!r.wake.held(epoch) && r.wake.quarantined());
		else assert(r.release());
	}
	for (unsigned at:{1u,2u}) for (unsigned ack:{0u,0x8001u,UINT32_MAX}) {
		Rig r;
		assert(r.acquire());
		samples=0;
		damageAt=at;
		damageValue=ack;
		assert(!r.wake.held(epoch) && samples==at);
		damageAt=0;
		assert(!r.wake.held(epoch) && r.wake.quarantined());
	}
	std::puts("PASS TL17 3 ownership samples around 2 ACKs, 3 revocations, 6 bad ACKs, sticky loss");
	scenario(None,Ok);
	for (Op op:{Gt,Render,Media,Stop,Root,Activate,Restore,Resume,SleepMedia,SleepRender,SleepGt}) {
		for (Fault f:{JustInTime,Expired,Backward,Error}) scenario(op,f);
		if (op!=Root) scenario(op,Frozen);
		if (op!=Root && op!=Activate && op!=Restore) scenario(op,Interrupt);
	}
	for (Op op:{Root,Activate,Restore}) scenario(op,Ambiguous);
	for (Op op:{Media,Stop,Activate,Restore,Resume,SleepMedia}) {
		scenario(op,LateReady);
		scenario(op,Unavailable); // a subsequent valid read cannot cure this
	}
	for (Op op:{Gt,Media,Root}) scenario(op,Gap);
	for (uint64_t invalid:{uint64_t(0),uint64_t(INT64_MAX),uint64_t(UINT64_MAX)}) {
		Rig r;
		m.time=invalid;
		assert(!r.acquire() && !m.issued && !m.live && !r.wake.quarantined());
		++tests;
	}
	{
		// Local cleanup failure must not mask an earlier clock refusal.
		Rig r;
		m.time=0; m.failDelete=true;
		assert(r.wake.acquire(r.scan.bar0,epoch,{0x46d4,0,true})==B_TIMED_OUT);
		assert(!m.issued && m.live==3 && !r.wake.quarantined());
		assert(r.release() && !m.live);
		++tests;
	}
	for (unsigned gap=0;gap<5;++gap) {
		Rig r;
		assert(r.acquire());
		if (gap==0) {
			const auto known=m.issued;
			--m.time;
			assert(!r.begin() && !r.park.attempted() && m.issued==known);
			++m.time;
			assert(r.release() && !m.live);
		} else {
			assert(r.begin());
			if (gap==1) {
				const auto known=m.issued;
				--m.time;
				assert(!r.dma.activate(image) && r.dma.state()==VtdRegisterLease::Armed
					&& m.issued==known && m.root==fw);
				++m.time;
				assert(r.park.finish() && r.release() && r.dma.release() && !m.live);
			} else {
				assert(r.dma.activate(image));
				if (gap==2) {
					const auto known=m.issued;
					--m.time;
					assert(!r.dma.restore() && r.dma.state()==VtdRegisterLease::Quarantine
						&& m.issued==known && m.root==image);
				} else {
					assert(r.dma.restore());
					if (gap==3) {
						const auto known=m.issued;
						--m.time;
						assert(!r.park.finish() && m.issued==known);
					} else {
						assert(r.park.finish());
						const auto known=m.issued;
						--m.time;
						assert(!r.release() && m.issued==known && r.wake.quarantined());
					}
				}
			}
		}
		++tests;
	}
	std::printf("PASS TL08 %u wait checks: GT/render, media, STOP, VT-d, clock boundaries, freezes, interruptions, release and handoff\n",tests);
}
