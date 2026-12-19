// SPDX-License-Identifier: MIT
#include "../experiments/run002/VtdSecondLevel.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;

alignas(4096) static uint64_t ram[7][512];
static constexpr uint64_t hostBase=UINT64_C(1)<<43;
static VtdSlPage pages[7];

static uint64_t walk(uint64_t iova,VtdSlImage image,VtdAccess access)
{
	auto pa=image.rootPhysical;
	for (unsigned shift=30;;shift-=9) {
		size_t p=(pa-hostBase)/4096;
		assert(p<image.used);
		const auto val=ram[p][(iova>>shift)&511];
		if ((val&uint8_t(access))!=uint8_t(access)) return 0;
		pa=val&~UINT64_C(4095);
		if (shift==12) return pa|(iova&4095);
	}
}

int main()
{
	for (unsigned i=0;i<7;++i) pages[i]={ram[i],hostBase+i*4096};
	const VtdSlMap valid[]={{0x1000,0x400000,VtdAccess::Read},
		{0x2000,0x500000,VtdAccess::ReadWrite},
		{0x200000,hostBase+0x10000,VtdAccess::Read},
		{kVaLimit-4096,0x600000,VtdAccess::ReadWrite}};
	VtdSlMap bad[4];
	for (unsigned i=0;i<10;++i) {
		for (unsigned j=0;j<4;++j) bad[j]=valid[j];
		VtdSlImage image{};
		ram[0][0]=42;
		ram[1][0]=83;
		switch(i) {
			case 0: bad[2].iova=bad[1].iova;break;
			case 1: bad[2].iova=0x100;break;
			case 2: bad[2].physical=pages[5].physical;break;
			case 3: bad[2].physical=bad[0].physical;break;
			case 4: bad[2].physical=UINT64_C(1)<<44;break;
			case 5: bad[2].access=static_cast<VtdAccess>(2);break;
			case 6: bad[3].iova=kVaLimit;break;
			case 7: bad[2].physical+=1;break;
			case 8: bad[0].physical=0;break;
			case 9: bad[0].iova=0;break;
		}
		assert(!buildVtdSecondLevel(pages,7,bad,4,44,image));
		assert(!image.used && !image.rootPhysical && ram[0][0]==42 && ram[1][0]==83);
	}
	VtdSlImage image{};
	assert(!buildVtdSecondLevel(pages,5,valid,4,44,image));
	assert(!buildVtdSecondLevel(pages,7,valid,4,53,image));
	assert(!buildVtdSecondLevel(pages,7,valid,4,39,image));
	assert(buildVtdSecondLevel(pages,7,valid,4,44,image) && image.used==6);
	assert(ram[0][0]==(pages[1].physical|3));
	assert(ram[1][0]==(pages[2].physical|3));
	assert(ram[2][1]==(valid[0].physical|1));
	assert(walk(0x1007,image,VtdAccess::Read)==0x400007);
	assert(!walk(0x1000,image,VtdAccess::ReadWrite));
	assert(walk(0x2000,image,VtdAccess::ReadWrite)==0x500000);
	assert(walk(valid[2].iova,image,VtdAccess::Read)==valid[2].physical);
	assert(walk(valid[3].iova,image,VtdAccess::ReadWrite)==valid[3].physical);
	assert(!walk(0x3000,image,VtdAccess::Read) && !walk(0x80000000,image,VtdAccess::Read));
	assert(!buildVtdSecondLevel(pages,7,valid,4,44,image)); // no re-use of a populated image
	puts("PASS: detached VT-d SLPT leaf permissions, PA/IOVA separation, aperture, atomic rejection and no aliases");
}
