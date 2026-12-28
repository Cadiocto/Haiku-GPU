// SPDX-License-Identifier: MIT
#include "NativeFrameArena.h"
#include "VtdPredecessor.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace n150_copy;
namespace {
VtdPredecessor prior{};
VtdMapPlan kept,pending;
struct Area { void* cpu; size_t length; };
Area areas[8]{};
unsigned n,attempt,check,revoked,del,drop;
bool held;
enum Fault { Good, Short, Alias, Forbidden, Prior, Fragmented, Last, Root, Outside,
	BadMap, Stale, Tables, TooMany, Changed, Drop, HostConflict, Late, Zero, TableDenied };
Fault fault;
constexpr uint64_t epoch=0x100000077;
constexpr DmaRange boot{kVaLimit-(2u<<20),2u<<20};
constexpr DmaRange reserved[]={{0x100000,4096},{0x200000,4096}};
constexpr RingInput in{4096,8192,12288,16384,0,0};
bool valid(void*,uint64_t e)
{
	return e==epoch && ++check!=revoked;
}
bool hold(void*) { assert(!held); held=true; pending=kept; return true; }
bool release(void*) { assert(held); if (fault==Drop && !drop++) return false; held=false; return true; }
bool map(void*,uint64_t,uint64_t&) { std::abort(); }
bool seal(void*) { std::abort(); }
bool mapPage(void*,uint64_t p,uint64_t& va,bool w)
{
	assert(held);
	va=boot.start+pending.count*4096;
	return appendVtdPrivate(pending,va,p,w || fault==BadMap?VtdAccess::ReadWrite:VtdAccess::Read);
}
int cookie;
FrameDomain domain()
{
	AddressRestrictions a{reserved,2,kVaLimit};
	return {epoch,0x500000,2,VtdAw::Three,boot,&kept,&pending,&prior,{a,a},
		{&cookie,hold,map,release,nullptr,seal,mapPage},valid};
}
void empty()
{
	for (auto a:areas) assert(!a.cpu);
	assert(!held);
}
void trial(Fault mode,unsigned revoke=0,unsigned fail=0)
{
	empty();
	fault=mode; revoked=revoke; check=n=del=drop=0; attempt=fail;
	NativeFrameArena arena;
	auto d=domain();
	if (mode==TooMany) prior.count=VtdPredecessor::maximum+1;
	if (mode==Changed) d.walk=VtdAw::Four;
	FrameSummary s{};
	const auto rc=arena.prepare(d,2,in,s);
	prior.count=1;
	if (mode==Good || mode==Changed || mode==Drop || mode==Late) {
		assert(rc==B_OK && s.epoch==epoch && s.version==1 && s.pages==4517 && s.runs==3);
		assert(s.grantBytes==(18u<<20) && s.slTables>9 && n==5);
		assert(arena.prepare(d,2,in,s)==B_BUSY);
		FrameList list{1,1920,1200,1,{{1,1,1919,1199,0,0,0,BltOperation::Copy}}};
		FrameKey key{};
		RingTails tails{};
		assert(arena.stage(epoch+1,list,key,tails)!=B_OK && !key.epoch);
		list.rect[0].w++;
		assert(arena.stage(epoch,list,key,tails)!=B_OK);
		list.rect[0].w--;
		if (mode==Late) {
			revoked=check+2;
			assert(arena.stage(epoch,list,key,tails)==B_NOT_ALLOWED && !key.epoch);
			assert(arena.stage(epoch,list,key,tails)==B_NOT_ALLOWED && !key.epoch);
		} else {
			for (int i=0;i<2;++i) {
				assert(arena.stage(epoch,list,key,tails)==B_OK && tails.workaround==160);
				auto k=key; ++k.epoch;
				assert(!arena.cancel(k) && arena.close()==B_BUSY);
				assert(arena.cancel(key) && !arena.cancel(key));
			}
		}
		if (mode==Good) {
			for (unsigned i=5;i>0;--i) {
				del=i;
				assert(arena.close()==B_BUSY && areas[i-1].cpu);
			}
		}
		if (mode==Drop) assert(arena.close()==B_BUSY && held);
	} else assert(rc!=B_OK && !s.version && !s.epoch);
	assert(arena.close()==B_OK && arena.close()==B_OK);
	empty();
}
}
area_id create_area(const char*,void** cpu,unsigned how,size_t size,unsigned lock,unsigned flags)
{
	assert(held && how==B_ANY_KERNEL_ADDRESS && lock==B_FULL_LOCK);
	assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA) && n<5);
	if (++n==attempt) return B_NO_MEMORY;
	*cpu=std::aligned_alloc(4096,size);
	assert(*cpu);
	memset(*cpu,0xd5,size);
	areas[n-1]={*cpu,size};
	return n;
}
status_t delete_area(area_id id)
{
	assert(id>=1 && id<=5 && areas[id-1].cpu);
	if (unsigned(id)==del) { del=0; return B_BUSY; }
	free(areas[id-1].cpu); areas[id-1]={};
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(count==1 && bytes==4096);
	for (unsigned i=0;i<n;++i) {
		const auto& a=areas[i];
		const auto offset=uintptr_t(ptr)-uintptr_t(a.cpu);
		if (!a.cpu || offset>=a.length) continue;
		uint64_t pa=(i+1)*UINT64_C(0x2000000)+offset;
		*out={pa,4096};
		if (i==2 && !offset) {
			if (fault==Alias) out->address=0x4000000;
			if (fault==Forbidden) out->address=0x200000;
			if (fault==Prior) out->address=prior.pages[0].physical;
			if (fault==Root) out->address=0x500000;
			if (fault==Outside) out->address=kVaLimit;
			if (fault==Zero) out->address=0;
			if (fault==HostConflict) out->address=0x2000000;
		}
		if (fault==Fragmented && i==2) out->address+=offset;
		if (fault==Short && i==1) out->size=2048;
		if (fault==Last && i==3 && offset==a.length-4096) return B_BAD_DATA;
		if (fault==TableDenied && i==4 && !offset) out->address=0x200000;
		if (fault==Tables && i==4) out->address=prior.pages[0].physical;
		return B_OK;
	}
	return B_BAD_DATA;
}
int main()
{
	prior.count=1; prior.pages[0].physical=0x600000;
	assert(preserveIdentity(kept,reserved[0]));
	for (auto mode:{Good,Changed,Drop,Late,Short,Alias,Forbidden,Prior,Fragmented,
			Last,Root,Outside,BadMap,Tables,TooMany,HostConflict,Zero,TableDenied}) trial(mode);
	for (unsigned i=1;i<=7;++i) trial(Stale,i);
	for (unsigned i=1;i<=5;++i) trial(Stale,0,i);
	puts("PASS detached frames: 4517 pages, 19 copy + global, 18 MiB separate IOVA, AW3/4, single BLT 1919x1199, 30 cases, 0 seals");
}
