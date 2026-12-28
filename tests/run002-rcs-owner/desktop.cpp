// SPDX-License-Identifier: MIT
// Real PTE issuer, DMA permissions, RCS image and execution code.
// All kernel services and registers are host RAM. Never fake a CSB event.
#include "NativeRcsDesktop.h"
#include "NativeRcsPlatform.h"
#include "NativeRcsPicture.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
using namespace n150_copy;

namespace {
constexpr uint64_t epoch=71, bus=0x2000000, host=0x7000000;
alignas(4096) uint64_t arena[NativeRcsBacking::pages][512];
alignas(4096) uint32_t regs[1024];
VtdMapPlan maps;
NativeRcsBacking backing;
NativeRcsDesktop desktop;
uint64_t* table;
const uint64_t* original;
bool active,allocated,bound,pin,refuse,mutate;
unsigned areas,binds,unbinds,requests;
int64_t elapsed=100;
constexpr DmaRange denied{0x40000000,0x100000};
constexpr AddressRestrictions limits{&denied,1,kVaLimit};

bool live(void*) { return active && allocated; }
bool reserve(void*,uint64_t pa,uint64_t& va,bool wr)
{
	assert(!active && requests<34 && pa==host+requests*4096);
	assert(wr==(!requests || requests==15 || requests==16 || requests>=18));
	va=bus+4096*requests++;
	return appendVtdPrivate(maps,va,pa,wr?VtdAccess::ReadWrite:VtdAccess::Read);
}
bool reject(void*) { assert(false); return false; }
const DmaOwner owner{&maps,reject,nullptr,reject,live,reject,reserve};
bool exclusive(void*,uint64_t e) { return e==epoch && live(nullptr); }
bool quiet(void*,uint64_t e) { return e==epoch && !bound; }
bool enter(void*,uint64_t e) { assert(e==epoch && !pin && bound); return pin=true; }
bool leave(void*,uint64_t e) { assert(e==epoch && pin && bound); pin=false; return true; }
bool bind(void*,uint64_t e,GgttSpan status)
{
	assert(e==epoch && active && !bound && !pin && !backing.releasable());
	assert(status.offset==8*kLeaseWindow+278*kGpuPage && table[278]==(bus|1));
	assert(table[205]==((bus+17*4096)|1));
	for (unsigned i=0;i<16;++i) assert(table[495+i]==((bus+(18+i)*4096)|1));
	for (unsigned i=0;i<512;++i) {
		assert(arena[0][i]==(i>=8 && i<20 ? UINT64_MAX:0));
		if (i!=205 && i!=278 && (i<495 || i==511)) assert(table[i]==original[i]);
	}
	assert(backing.discard()==B_BUSY);
	assert(!desktop.close());
	++binds;
	regs[0x80/4]=status.offset;
	regs[0x9c/4]=0x200;
	regs[0x29c/4]=8;
	bound=true;
	return !refuse;
}
bool unbind(void*,uint64_t e)
{
	assert(e==epoch && active && !pin && !regs[0x550/4]);
	++unbinds;
	bound=false;
	memset(regs,0,sizeof(regs));
	return true;
}
// Only emulate the hardware's masked MI_MODE store in the RAM page.
// All binding, PTE checks, publication and quarantine use production code.
struct RamRegisters {
	static void store(volatile uint32_t* page,unsigned reg,uint32_t value) {
		assert(page==regs && pin && active && !backing.releasable());
		if (reg==0x9c) {
			assert(value==0x1000000 && regs[0x9c/4]==0x300);
			regs[0x9c/4]&=~0x100u;
		} else {
			assert(reg==0x80 && value==8*kLeaseWindow+278*kGpuPage);
			assert(table[278]==(bus|1));
			regs[reg/4]=value;
		}
	}
};
bool vertex(void*,uint64_t h,uint64_t s,uint32_t offset,uint32_t (&out)[12])
{
	assert(h==17 && s==33 && !offset && active && !bound);
	const float corners[][2]={{-.75f,-.75f},{.75f,-.75f},{.75f,.75f},{-.75f,.75f}};
	for (unsigned j=0;j<3;++j) {
		const float v[]={corners[j][0],corners[j][1],.5f,1};
		memcpy(out+j*4,v,sizeof(v));
	}
	return true;
}
}
area_id create_area(const char* label,void** out,unsigned spec,size_t bytes,unsigned lock,unsigned prot)
{
	assert(!strcmp(label,"N150 desktop RCS") && !allocated && !active && bytes==sizeof(arena));
	assert(spec==B_ANY_KERNEL_ADDRESS && lock==B_FULL_LOCK && prot==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	++areas;
	allocated=true;
	*out=arena;
	return 52;
}
status_t delete_area(area_id id)
{
	assert(!active && allocated && id==52);
	allocated=false;
	return B_OK;
}
status_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(allocated && bytes==4096 && count==1);
	const auto offset=uintptr_t(ptr)-uintptr_t(arena);
	assert(offset<sizeof(arena) && !(offset%4096));
	*out={host+offset+(mutate && offset==33*4096 ? 4096:0),4096};
	return B_OK;
}

void exerciseDesktop(n150_rcs_grant& gate,const n150_va_ticket&,uint64_t* cpu,const uint64_t* before)
{
	table=cpu;
	original=before;
	for (unsigned i=0;i<7;++i) assert(appendVtdPrivate(maps,0x1000000+4096*i,0x1800000+4096*i));
	assert(backing.reserve(epoch,owner,{limits,limits})==B_OK);
	assert(backing.reserve(epoch,owner,{limits,limits})==B_BUSY);
	assert(areas==1 && requests==34 && maps.count==41);
	for (auto walk:{VtdAw::Three,VtdAw::Four})
		assert(vtdSlTableCount(maps.maps,maps.count,39,walk));
	const RcsPlatformLease engine{&maps,regs,exclusive,enter,leave,bind,
		[](void*,uint64_t) { assert(false); return false; },unbind,[](void*) { return elapsed; }};
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const auto run=[&](unsigned seq) {
		return desktop.submit(backing,gate,engine,quiet,{0,4800*1920},nullptr,0,profile,3,
			{&maps,vertex},{17,33,0,seq,0x32543628},0,200);
	};
	using Result=NativeRcsDesktop::Result;
	assert(run(1)==Result::Rejected && desktop.close());
	active=true;
	mutate=true;
	assert(run(1)==Result::Rejected && !binds && requests==34);
	assert(desktop.close() && !memcmp(cpu,before,4096));
	mutate=false;
	refuse=true;
	for (unsigned i=1;i<=4;++i) {
		assert(run(i)==Result::Rejected && binds==i && bound && !regs[0x550/4]);
		assert(run(i)==Result::Busy && !backing.releasable());
		assert(desktop.close() && !bound && backing.releasable() && !memcmp(cpu,before,4096));
	}
	assert(unbinds==5 && areas==1 && requests==34);
	const auto child=fork();
	assert(child>=0);
	if (!child) {
		refuse=false;
		assert(run(5)==Result::Waiting && regs[0x550/4]==1 && bound && !pin);
		assert(regs[0x510/4]==((8*kLeaseWindow+495*kGpuPage)|0x11d));
		uint32_t out[1024]{};
		assert(desktop.poll(out)==Result::Waiting);
		elapsed=200;
		assert(desktop.poll(out)==Result::Quarantine && !desktop.close());
		assert(backing.discard()==B_BUSY && !backing.releasable() && bound);
		for (auto pixel:out) assert(!pixel);
		_exit(0);
	}
	int status=0;
	assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	const auto integrated=fork();
	assert(integrated>=0);
	if (!integrated) {
		regs[0x29c/4]=8;
		regs[0x9c/4]=0x300;
		regs[0x234/4]=1;
		using Platform=rcs_detail::Platform<RamRegisters>;
		Platform platform;
		RcsRetainedOwner resident{&maps,regs,exclusive,
			[](void*,uint64_t e,bool){ assert(e==epoch && !pin); return pin=true; },
			[](void*,uint64_t e,bool){ assert(e==epoch && pin); pin=false; return true; },
			[](void*){ return elapsed; },[](void*,unsigned){ assert(false); }};
		assert(platform.open(resident,{epoch,3,1,1}));
		assert(desktop.submit(backing,gate,platform.lease(),Platform::unbound,
			{0,4800*1920},nullptr,0,profile,3,{&maps,vertex},{17,33,0,5,0x32543628},
			0,200)==Result::Waiting);
		assert(regs[0x550/4]==1 && regs[0x9c/4]==0x200 && !pin);
		uint32_t out[1024]{};
		assert(desktop.poll(out)==Result::Waiting);
		elapsed=200;
		assert(desktop.poll(out)==Result::Quarantine && !desktop.close());
		assert(!platform.finish() && platform.retained() && !backing.releasable());
		assert(table[278]==(bus|1) && regs[0x80/4]==8*kLeaseWindow+278*kGpuPage);
		_exit(0);
	}
	assert(waitpid(integrated,&status,0)==integrated && WIFEXITED(status) && !WEXITSTATUS(status));
	// Check the independent classifier using host buffers only. No
	// receipt, HWSP record or DMA output is manufactured in this test.
	for (const auto tie:{kRcsColor,kRcsPoison}) {
		uint32_t out[1024]{};
		for (unsigned i=0;i<1024;++i) {
			const auto x=i%32,y=i/32;
			out[i]=x>=4 && x<28 && y>=4 && y<28 && x>=y
				? (x==y ? tie:kRcsColor):kRcsPoison;
		}
		assert(rcs_detail::matchesPicture(out));
		for (auto& pixel:out) {
			pixel^=kRcsPoison^kRcsColor;
			assert(!rcs_detail::matchesPicture(out));
			pixel^=kRcsPoison^kRcsColor;
		}
	}
	for (bool remap:{true,false}) {
		const auto scene=fork();
		assert(scene>=0);
		if (!scene) {
			regs[0x29c/4]=8;
			regs[0x9c/4]=0x300;
			regs[0x234/4]=1;
			static rcs_detail::Picture<rcs_detail::Platform<RamRegisters>> picture;
			const RcsSceneKey key{epoch,7,1,77,2,1};
			uint32_t rejected[1024]{};
			assert(!picture.bind({}) && picture.bind(key) && !picture.bind(key));
			assert(!picture.readback(key,rejected));
			RcsRetainedOwner resident{&maps,regs,exclusive,
				[](void*,uint64_t e,bool){ assert(e==epoch && !pin); return pin=true; },
				[](void*,uint64_t e,bool){ assert(e==epoch && pin); pin=false; return true; },
				[](void*){ return elapsed; },[](void*,unsigned d){ assert(!pin); elapsed+=d; }};
			auto qualified=profile;
			const auto attempt=[&]() {
				return picture.verify(backing,gate,resident,{epoch,3,1,1},
					{0,4800*1920},nullptr,0,qualified,3,200);
			};
			qualified.rpcsQualified=false;
			assert(attempt()==B_NOT_SUPPORTED && !picture.retained() && !regs[0x550/4]);
			qualified=profile;
			assert(attempt()==B_NOT_SUPPORTED && !picture.retained() && !regs[0x550/4]);
			const Topology46d4 topo{epoch,3,1,1};
			const RcsFuseSample sample{0x18,1,3};
			for (auto bad:{RcsFuseSample{255,1,3},RcsFuseSample{0x18,0,3},
				RcsFuseSample{0x18,2,3},RcsFuseSample{0x18,1,7}}) {
				assert(!nativeRcsProfile(topo,bad,bad,true,true,qualified));
				assert(!nativeRcsProfile(topo,sample,bad,true,true,qualified));
				assert(!qualified.rpcsQualified);
			}
			assert(!nativeRcsProfile(topo,sample,sample,true,false,qualified));
			assert(!nativeRcsProfile(topo,sample,sample,false,true,qualified));
			assert(nativeRcsProfile(topo,sample,sample,true,true,qualified));
			assert(qualified.rpcs==0x80041000);
			mutate=remap;
			if (remap) {
				assert(attempt()==B_NOT_ALLOWED && !picture.retained() && !regs[0x550/4]);
				assert(backing.releasable() && !memcmp(cpu,before,4096));
			} else {
				assert(attempt()==B_BUSY && picture.retained() && regs[0x550/4]==1);
				assert(!backing.releasable() && backing.discard()==B_BUSY && elapsed==200);
				assert(table[278]==(bus|1) && regs[0x80/4]==8*kLeaseWindow+278*kGpuPage);
			}
			assert(!pin && attempt()==B_BUSY);
			assert(!picture.readback(key,rejected));
			for (auto p:rejected) assert(!p);
			_exit(0);
		}
		assert(waitpid(scene,&status,0)==scene && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	active=false;
	assert(backing.discard()==B_OK && !allocated && desktop.close());
	puts("PASS desktop RCS 34 pinned pages, 7+18 PTE, 1 remap refusal, 4 partial bind returns, 3 RAM LOAD timeouts retained including one-shot picture, 2048 host classifier negatives, GPU=NOT_RUN");
}
