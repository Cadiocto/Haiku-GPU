// SPDX-License-Identifier: MIT
// No physical memory, grants or MMIO. Exercise both supported AW layouts.
#include "../experiments/run002/VtdPredecessor.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace n150_copy;

namespace {
constexpr uint64_t cap4=UINT64_C(0x1c0000c40660462);
constexpr uint64_t cap3=(cap4&~(UINT64_C(1)<<10))|(UINT64_C(1)<<9);
constexpr auto three=VtdAw::Three, four=VtdAw::Four;
static_assert(vtdWalks(cap4)==4 && vtdPreferred(vtdWalks(cap4))==four);
static_assert(vtdLargePageSupport(cap4)==3 && vtdLargePageEncodingValid(cap4));
static_assert(vtdMgaWidth(cap4)==39 && !vtdSnoopControl(UINT64_C(0x29a00f0505e)));
static_assert(vtdSnoopControl(UINT64_C(0x29a00f050de)));
constexpr uint64_t badSllps=(cap4&~(UINT64_C(15)<<34))|(UINT64_C(2)<<34);
static_assert(!vtdLargePageEncodingValid(badSllps));
static_assert(vtdWalks(cap3)==2 && vtdPreferred(vtdWalks(cap3|cap4))==three);
static_assert(vtdPreferred(vtdWalks(0))==VtdAw::Invalid && !vtdWalks(UINT64_MAX));
static_assert(!vtdWalks(cap4-(1u<<16)) && !vtdSupports(6,VtdAw::Invalid));
constexpr uint64_t base=UINT64_C(1)<<34, limit=UINT64_C(1)<<39;
alignas(4096) uint64_t mem[130][512];
VtdSlPage pages[130];
VtdPredecessor snapshot;
unsigned reads=0;
bool readOld(void*,uint64_t pa,uint64_t* out)
{
	++reads;
	if ((pa&4095) || pa<base || pa>=base+sizeof(mem)) return false;
	memcpy(out,mem[(pa-base)/4096],4096);
	return true;
}
void refuse(VtdSlMap map,size_t n,VtdAw aw=four)
{
	memset(mem,0xa5,sizeof(mem));
	VtdSlImage image{};
	assert(!buildVtdSecondLevel(pages,n,&map,1,39,image,aw));
	assert(!image.used && !image.rootPhysical && image.aw==VtdAw::Invalid);
	for (const auto& page:mem)
		for (auto word:page) assert(word==UINT64_C(0xa5a5a5a5a5a5a5a5));
}
}
int main()
{
	for (unsigned i=0;i<130;++i) pages[i]={mem[i],base+i*4096};
	constexpr auto ro=VtdAccess::Read, rw=VtdAccess::ReadWrite;
	constexpr VtdSlMap top{limit-4096,0x500000,ro};
	// No increased IOVA or host addressability and no in-place partial writes.
	refuse({limit,0x500000,ro},4);
	refuse({limit-4096,0x500000,ro,2},4);
	refuse({0x1000,limit,rw},4);
	refuse(top,3); refuse(top,4,VtdAw::Invalid);
	for (unsigned i=0;i<4;++i) refuse({0x1000,base+i*4096,rw},4);
	const VtdSlMap span{0x200000,0x10000000,rw,125*512};
	assert(vtdSlTableCount(&span,1,39,four)==128 && vtdSlTableCount(&span,1,39,three)==127);
	VtdSlImage large{};
	assert(buildVtdSecondLevel(pages,128,&span,1,39,large,four) && large.used==128);
	refuse({span.iova,span.physical,rw,span.pageCount+1},128);
	// The final legal IOVA resolves through PML4[0], PDP[511], PD[511], PT[511].
	VtdSlImage image{};
	assert(buildVtdSecondLevel(pages,4,&top,1,39,image,four));
	assert(image.used==4 && image.aw==four && image.rootPhysical==base);
	assert(mem[0][0]==((base+4096)|3));
	for (unsigned i=1;i<512;++i) assert(!mem[0][i]);
	assert(mem[1][511]==((base+8192)|3) && mem[2][511]==((base+12288)|3)
		&& mem[3][511]==(top.physical|1));
	assert(buildVtdDedicatedRoot(pages[4],pages[5],image,39,2));
	assert(mem[5][33]==0x202 && mem[5][32]==(base|1));
	const auto capture=[](uint8_t supported) {
		reads=0;
		return snapshotVtdPredecessor(base+16384,39,{nullptr,readOld},snapshot,supported);
	};
	assert(capture(4) && reads==6 && snapshot.count==6);
	assert(capture(6) && reads==6 && snapshot.count==6);
	assert(!capture(2) && reads==2 && !snapshot.count);
	assert(!capture(0) && !reads);
	for (auto word:{0x200,0x203,0x20a,0x212,0x1020202}) {
		mem[5][33]=word;
		assert(!capture(4) && reads==2);
	}
	mem[5][33]=0x202;
	mem[0][511]=(base+32768)|3;
	assert(!capture(4) && reads==3 && !snapshot.count);
	mem[0][511]=0;
	mem[0][0]=base|3;
	assert(!capture(4) && reads==3);
	mem[0][0]=(base+4096)|0x83;
	assert(!capture(4) && reads==3);
	mem[0][0]=(base+4096)|3;
	assert(capture(4));
	mem[0][0]^=2;
	uint64_t scratch[512]{};
	assert(!matchVtdPredecessor(snapshot,{nullptr,readOld},scratch));
	puts("PASS: four-level VT-d, exact 39-bit limit, table budget, no partial writes, AW/legacy tree validation");
}
