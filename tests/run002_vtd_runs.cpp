// SPDX-License-Identifier: MIT
// Detached, mock VM only. All addresses below are synthetic.
#include "../experiments/run002/kernel/NativeVtdImage.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace n150_copy;
namespace {
constexpr auto rw=VtdAccess::ReadWrite;
constexpr auto ro=VtdAccess::Read;
constexpr uint64_t base=UINT64_C(1)<<35;
constexpr uint64_t limit=UINT64_C(1)<<39;
alignas(4096) uint64_t arena[130][512];
VtdSlPage table[128];
uint64_t collision=0;
size_t allocated=0;
unsigned releases=0;
int collideAt=-1;

uint64_t leaf(uint64_t va,size_t used)
{
	size_t i=0;
	for (unsigned shift=30;shift>12;shift-=9) {
		const auto e=arena[i][(va>>shift)&511];
		if (!e) return 0;
		assert((e&4095)==3 && e>=base);
		i=(e-base)>>12;
		assert(i<used);
	}
	return arena[i][(va>>12)&511];
}

void bad(const VtdSlMap* runs,size_t count)
{
	memset(arena,0xa5,sizeof(arena));
	VtdSlImage image{};
	assert(!buildVtdSecondLevel(table,128,runs,count,39,image));
	assert(!image.used && !image.rootPhysical);
	for (const auto& page:arena)
		for (auto word:page) assert(word==UINT64_C(0xa5a5a5a5a5a5a5a5));
}
}
area_id create_area(const char*,void** cpu,unsigned,size_t len,unsigned lock,unsigned)
{
	assert(lock==B_FULL_LOCK && len && len<=sizeof(arena) && !(len%4096));
	allocated=len/4096;
	memset(arena,0xa5,sizeof(arena));
	*cpu=arena;
	return 9;
}
status_t delete_area(area_id id)
{
	assert(id==9);
	++releases;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t len,physical_entry* out,int32_t count)
{
	const uintptr_t delta=reinterpret_cast<uintptr_t>(ptr)-reinterpret_cast<uintptr_t>(arena);
	assert(count==1 && len==4096 && !(delta%4096) && delta/4096<allocated);
	*out={int(delta/4096)==collideAt ? collision : base+delta,len};
	return B_OK;
}
int main()
{
	for (unsigned i=0;i<128;++i) table[i]={arena[i],base+i*4096};
	// A 68 MiB range straddling a 1 GiB boundary, a sparse pair, and a
	// neighbouring RO page with no implicit permission coalescing.
	constexpr unsigned many=68*256;
	const VtdSlMap runs[]={{0x1000,0x500000,ro,2},{0x4000,0x900000,rw},
		{0x3c000000,0x120000000,rw,many},{0x40400000,0x1000000,ro}};
	VtdSlImage image{};
	assert(buildVtdSecondLevel(table,128,runs,4,39,image) && image.used==39);
	for (const auto& r:runs)
		for (unsigned k=0;k<r.pageCount;++k) {
			const auto d=uint64_t(k)*4096;
			assert(leaf(r.iova+d,image.used)==((r.physical+d)|uint8_t(r.access)));
		}
	assert(!leaf(0,image.used) && !leaf(0x3000,image.used) && !leaf(0x40401000,image.used));
	// Inclusive top leaf, exact 128-table budget and one-page overrun.
	VtdSlMap bound{limit-8192,limit-8192,rw,2};
	image={};
	assert(buildVtdSecondLevel(table,3,&bound,1,39,image));
	assert(leaf(limit-4096,3)==((limit-4096)|3));
	bound={0x200000,0x60000000,rw,126*512};
	image={};
	assert(buildVtdSecondLevel(table,128,&bound,1,39,image) && image.used==128);
	++bound.pageCount;
	bad(&bound,1);
	VtdSlMap invalid[]={{0x1000,0x1000,ro,0},{limit-4096,0x1000,ro,2},
		{0x2000,limit-4096,rw,2},{0x2000,0x2000,ro,UINT32_MAX},
		{0x4000,base-8192,ro,4},{0x4000,base-4096,ro,2}};
	for (const auto& x:invalid) bad(&x,1);
	VtdSlMap pair[]={{0x1000,0x9000,rw,4},{0x4000,0x10000,ro,3}};
	bad(pair,2); // IOVA intersection
	pair[1]={0x5000,0x8000,ro,2};
	bad(pair,2); // PA intersection from left
	pair[1]={0x5000,0xc000,ro,2};
	bad(pair,2); // PA intersection from right
	pair[1]={0x5000,0x8000,ro,8};
	bad(pair,2); // enclosing PA range
	pair[1]={0x5000,0xd000,ro,2};
	image={};
	assert(buildVtdSecondLevel(table,3,pair,2,39,image));
	assert(leaf(0x4000,3)==0xc003 && leaf(0x5000,3)==0xd001);
	// A table page must not be hidden anywhere inside the payload.
	NativeVtdImage native;
	assert(native.prepare(runs,4,39,2)==B_OK && allocated==41);
	assert(native.discard()==B_OK);
	const auto n=allocated;
	for (unsigned i=0;i<n;++i) {
		collideAt=int(i);
		collision=runs[2].physical+uint64_t(8888)*4096;
		assert(native.prepare(runs,4,39,2)==B_BAD_DATA);
		assert(releases==i+2);
	}
	assert(releases==n+1);
	puts("PASS: run boundaries, sparse leaves, access, overflows, 128-table cap, 41 interior collisions incl. root/context");
}
