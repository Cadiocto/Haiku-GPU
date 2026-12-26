// SPDX-License-Identifier: MIT
// Use the production owner and AML fence. Only the module loader, signed
// kernel clock and platform retain/release callbacks are simulated.
#include "NativeVtdOwner.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace n150_copy;

namespace {
VtdAmlFence fence;
uint64_t firmware=0,generation=0;
int64_t tick=0;
unsigned gets=0,putsCount=0,reads=0,holds=0,drops=0,retains=0,returns=0;
bool denyGet=false,denyPut=false,denyRetain=false,denyReturn=false,denyDrop=false;
n150_aml_vtd_info module={{RENKU_N150_AML_VTD,0,nullptr},
	[](uint64_t epoch,const AmlRange* r,size_t count)->status_t {
		++holds;
		assert(!firmware && count==5);
		if (!fence.hold(epoch,r,count)) return B_BUSY;
		generation=epoch;
		return B_OK;
	},
	[](uint64_t epoch) { return fence.live(epoch); },
	[](uint64_t epoch)->status_t {
		assert(!firmware && epoch==generation);
		++drops;
		return !denyDrop && fence.drop(epoch) ? B_OK : B_BUSY;
	}};
const NativeVtdPlatform platform={nullptr,
	[](void*,uint64_t e,const DmarLayout&,const NativeScanoutInfo&) {
		assert(fence.live(generation) && !firmware);
		++retains;
		if (denyRetain) return false;
		firmware=e;
		return true;
	},
	[](void*,uint64_t e) { return e && e==firmware; },
	[](void*,uint64_t e) {
		assert(fence.live(generation) && e && e==firmware);
		if (denyReturn) return false;
		++returns;
		firmware=0;
		return true;
	}};
}

int64_t system_time() { ++reads; return tick; }
status_t get_module(const char* name,module_info** out)
{
	assert(!strcmp(name,RENKU_N150_AML_VTD) && gets==putsCount);
	if (denyGet) return B_BUSY;
	++gets;
	*out=&module.info;
	return B_OK;
}
status_t put_module(const char* name)
{
	assert(!strcmp(name,RENKU_N150_AML_VTD) && gets==putsCount+1);
	assert(!firmware && !fence.resident());
	++putsCount;
	return denyPut ? B_BUSY : B_OK;
}

int main()
{
	DmarLayout d{};
	d.unitCount=2; d.addressBits=39;
	d.units[0].mmio=0xfed90000; d.units[1].mmio=0xfed91000;
	NativeScanoutInfo s{};
	s.bar0={0x90000000,16u<<20}; s.bar2={0xa0000000,256u<<20};
	s.stolen={0x70000000,32u<<20}; s.ecam={0xe0010000,4096}; s.backing.pages=kScanoutPages;
	TransitionClock clock;
	assert(clock.observe(100)); // boot launch lower bound
	NativeVtdOwner owner(platform,&clock);
	auto ops=owner.callbacks();
	const auto hold=[&](uint64_t e) { return ops.hold(ops.cookie,e,d,s); };
	const auto live=[&](uint64_t e) { return ops.live(ops.cookie,e); };
	const auto drop=[&](uint64_t e) { return ops.drop(ops.cookie,e); };

	denyGet=true;
	assert(!hold(1) && !reads && !putsCount);
	denyGet=false;
	const auto reject=[&](int64_t sample) {
		tick=sample;
		const auto before=clock.last();
		const auto attempts=gets,called=holds;
		assert(!hold(2) && !live(2) && !drop(2));
		assert(gets==attempts+1 && reads==gets && putsCount==gets && holds==called);
		assert(clock.last()==before && !firmware && !fence.resident());
	};
	reject(-1); reject(INT64_MIN); reject(0); reject(99); reject(100);
	tick=101;
	assert(hold(1) && live(1) && generation==101 && clock.last()==101);
	assert(!hold(2) && !live(2) && !drop(2) && live(1));
	tick=-1; // release cannot depend on another valid time sample
	assert(drop(1) && !drop(1) && gets==putsCount && reads==gets);
	tick=102;
	assert(!hold(1) && clock.last()==101 && !fence.resident());
	reject(101); reject(100);
	assert(clock.observe(150)); // another boot stage advanced the same clock
	reject(149); reject(150);
	tick=151;
	assert(hold(2) && live(2) && drop(2) && generation==151);

	// Refusal by the real fence and a partial platform acquisition must
	// unwind only the layers actually acquired, in reverse order.
	assert(fence.begin(AmlWriter::Pci,0,1));
	tick=152;
	assert(hold(3) && !live(3) && drop(3) && retains==2 && drops==2);
	fence.end();
	denyRetain=true;
	tick=153;
	assert(hold(4) && !live(4) && drop(4) && retains==3 && returns==2 && drops==3);
	denyRetain=false;
	tick=154;
	assert(hold(5) && live(5));
	denyReturn=true;
	assert(!drop(5) && !live(5) && !hold(6) && fence.resident() && returns==2);
	denyReturn=false;
	denyDrop=true;
	assert(!drop(5) && !live(5) && !hold(6) && fence.resident() && returns==3);
	denyDrop=false;
	assert(drop(5) && returns==3 && gets==putsCount && reads==gets);

	// An uncertain put after rejecting a bad clock is cleanup-only. No
	// fabricated live lease, re-entry, duplicate put or firmware callback.
	tick=-1; denyPut=true;
	const auto before=gets;
	assert(hold(6) && !live(6) && !drop(6));
	tick=155; denyPut=false;
	assert(!hold(7) && !drop(6) && !drop(7) && gets==before+1 && gets==putsCount);
	assert(reads==gets && clock.last()==154 && retains==4 && !fence.resident());
	std::puts("PASS TL09 signed AML clock, shared generation, rollback, stalled tick, ordered release and lost put");
}
