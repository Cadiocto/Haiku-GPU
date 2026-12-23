// SPDX-License-Identifier: MIT
// Synthetic, non-hardware VT-d predecessor parser regression suite.
#include "../experiments/run002/VtdPredecessor.h"
#include <assert.h>
#include <initializer_list>
#include <stdio.h>
#include <string.h>
using namespace n150_copy;

namespace {
constexpr uint64_t base=0x800000;
constexpr size_t pageCount=140;
alignas(4096) uint64_t pages[pageCount][512];
uint64_t scratch[512];
size_t reads;
int deny=-1;
constexpr VtdPredecessorCaps caps3{kVtdThree,3,false};
constexpr VtdPredecessorCaps noLarge3{kVtdThree,0,false};
constexpr VtdPredecessorCaps caps4{kVtdFour,3,false};
constexpr VtdPredecessorCaps caps3Snoop{kVtdThree,3,true};

bool readPage(void*,uint64_t pa,uint64_t* dst)
{
	if (!dst || pa<base || (pa-base)/4096>=pageCount || (pa&4095))
		return false;
	const size_t index=(pa-base)/4096;
	++reads;
	if (int(index)==deny) return false;
	memcpy(dst,pages[index],4096);
	return true;
}

VtdOldRead reader{nullptr,readPage};
VtdPredecessor prior;

void reset()
{
	memset(pages,0,sizeof(pages));
	memset(scratch,0,sizeof(scratch));
	prior.count=0;
	prior.failureLevel=0;
	prior.failureIndex=0;
	reads=0;
	deny=-1;
}

void prefix(uint8_t aw=1)
{
	pages[0][0]=(base+4096)|1;
	pages[1][32]=(base+8192)|1;
	pages[1][33]=0x200|aw;
}

void simpleTree(uint8_t aw=1)
{
	prefix(aw);
	pages[2][0]=(base+12288)|3;
	pages[3][0]=(base+16384)|3;
	pages[4][0]=UINT64_C(0x400000003);
}

void simpleTree4()
{
	prefix(2);
	pages[2][0]=(base+12288)|3;
	pages[3][0]=(base+16384)|3;
	pages[4][0]=(base+20480)|3;
	pages[5][0]=UINT64_C(0x400000003);
}

void expectFailure(VtdPredecessorFailure expected,const char* label,
	VtdPredecessorCaps caps=caps3,uint64_t root=base)
{
	VtdPredecessorFailure got=VtdPredecessorFailure::None;
	assert(!snapshotVtdPredecessor(root,39,reader,prior,caps,&got));
	assert(prior.count==0 && got==expected);
	printf("PASS synthetic predecessor refusal: %s\n",label);
}
}

int main()
{
	VtdPredecessorFailure reason=VtdPredecessorFailure::None;

	reset();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==1 && prior.pages[0].physical==base);
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reads==2);
	puts("PASS synthetic empty legacy root and unchanged re-read");

	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==5 && prior.contains(base+16384));
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reads==10);
	puts("PASS synthetic three-level 4-KiB predecessor");

	reset(); simpleTree4();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps4,&reason));
	assert(prior.count==6 && prior.contains(base+20480));
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reads==12);
	puts("PASS synthetic four-level 4-KiB predecessor");

	// SS-PTE bit 7 is ignored; it is not the PS selector at level 1.
	reset(); simpleTree(); pages[4][0]|=UINT64_C(1)<<7;
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==5);
	puts("PASS level-1 SS-PTE bit 7 ignored without large-page capability");

	// R and W are independent permissions for entries that participate
	// in translation. R-only, W-only and RW mappings are all representable.
	for (uint64_t permissions : {UINT64_C(1),UINT64_C(2),UINT64_C(3)}) {
		reset(); prefix();
		pages[2][0]=(base+12288)|permissions;
		pages[3][0]=(base+16384)|permissions;
		pages[4][0]=UINT64_C(0x400000000)|permissions;
		assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
		assert(prior.count==5);
	}
	puts("PASS independent R/W permission combinations in active pointers and leaves");

	// R=W=0 makes an entry inactive. Stale address/reserved bits cannot cause
	// a child-table read or ownership claim.
	reset(); prefix();
	pages[2][0]=(base+12288)|(UINT64_C(1)<<62); // inactive + reserved bit
	pages[3][0]=(base+16384)|3;
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==3 && !prior.contains(base+12288)
		&& !prior.contains(base+16384) && reads==3);
	puts("PASS R=W=0 pointer is not dereferenced or retained");

	// A no-permission PTE is also inactive and not a mapped leaf.
	reset(); simpleTree();
	pages[4][0]=UINT64_C(0x400000000);
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==5);
	puts("PASS R=W=0 PTE is treated as an inactive entry");
	reset(); prefix();
	pages[2][0]=(base+12288)|3;
	pages[3][0]=UINT64_C(0x200000)|UINT64_C(0x83);
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==4 && prior.contains(base+12288));
	assert(!prior.contains(UINT64_C(0x200000)) && reads==4);
	puts("PASS valid capability-gated 2-MiB terminal leaf and table-only ownership");

	reset(); prefix();
	pages[2][0]=UINT64_C(0x40000000)|UINT64_C(0x83);
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==3 && !prior.contains(UINT64_C(0x40000000)) && reads==3);
	puts("PASS valid capability-gated 1-GiB terminal leaf");

	reset(); prefix();
	pages[2][0]=(base+12288)|3;
	pages[2][1]=UINT64_C(0x40000000)|UINT64_C(0x83);
	pages[3][0]=UINT64_C(0x200000)|UINT64_C(0x83);
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	assert(prior.count==4 && !prior.contains(UINT64_C(0x200000))
		&& !prior.contains(UINT64_C(0x40000000)));
	puts("PASS mixed 2-MiB and 1-GiB terminal leaves");

	reset(); prefix(); pages[2][0]=(base+12288)|3;
	pages[3][0]=UINT64_C(0x200000)|UINT64_C(0x83);
	expectFailure(VtdPredecessorFailure::LargePage,"2-MiB without SLLPS[0]",noLarge3);
	assert(prior.failureLevel==2 && prior.failureIndex==0);
	reset(); prefix(); pages[2][0]=UINT64_C(0x40000000)|UINT64_C(0x83);
	expectFailure(VtdPredecessorFailure::LargePage,"1-GiB without SLLPS[1]",noLarge3);
	assert(prior.failureLevel==3 && prior.failureIndex==0);

	reset(); prefix(); pages[2][0]=UINT64_C(0x40000000)|UINT64_C(0x883);
	expectFailure(VtdPredecessorFailure::InvalidEntry,"SNP without ECAP.SC",caps3);
	reset(); prefix(); pages[2][0]=UINT64_C(0x40000000)|UINT64_C(0x883);
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3Snoop,&reason));
	puts("PASS ECAP.SC gates SNP in second-stage superpage");

	reset(); simpleTree4(); pages[2][0]=(base+12288)|UINT64_C(0x83);
	expectFailure(VtdPredecessorFailure::InvalidEntry,"PS at forbidden level 4",caps4);
	assert(prior.failureLevel==4 && prior.failureIndex==0);
	reset(); prefix(); pages[2][0]=(base+12288)|3;
	pages[3][0]=UINT64_C(0x201000)|UINT64_C(0x83);
	expectFailure(VtdPredecessorFailure::InvalidEntry,"malformed 2-MiB alignment",caps3);
	reset(); prefix(); pages[2][0]=UINT64_C(0x40001000)|UINT64_C(0x83);
	expectFailure(VtdPredecessorFailure::InvalidEntry,"malformed 1-GiB alignment",caps3);
	reset(); simpleTree(); pages[4][0]|=UINT64_C(1)<<39;
	expectFailure(VtdPredecessorFailure::InvalidEntry,"HPA bit above 39-bit HAW");
	reset(); simpleTree(); pages[4][0]|=UINT64_C(1)<<62;
	expectFailure(VtdPredecessorFailure::InvalidEntry,"reserved second-stage bit 62");
	reset(); prefix(); pages[2][0]=(base+12288)|3|(UINT64_C(1)<<11);
	expectFailure(VtdPredecessorFailure::InvalidEntry,"reserved pointer bit 11");
	reset(); simpleTree(); pages[4][0]|=UINT64_C(1)<<11;
	expectFailure(VtdPredecessorFailure::InvalidEntry,"PTE SNP without SC");

	reset(); expectFailure(VtdPredecessorFailure::InvalidInput,"zero root address",caps3,0);
	reset();
	assert(!snapshotVtdPredecessor(base,38,reader,prior,caps3,&reason));
	assert(prior.count==0 && reason==VtdPredecessorFailure::InvalidInput);
	puts("PASS host-address width below parser profile");
	reset(); deny=0;
	expectFailure(VtdPredecessorFailure::ReadFailed,"root page read failure");
	reset(); pages[0][2]=(base+4096)|1;
	expectFailure(VtdPredecessorFailure::RootForeignEntry,"foreign root entry");
	reset(); pages[0][0]=(base+4096);
	expectFailure(VtdPredecessorFailure::RootPointerInvalid,"root pointer without present");
	reset(); pages[0][0]=(base+4096)|1; pages[1][0]=1;
	expectFailure(VtdPredecessorFailure::ContextForeignEntry,"foreign context entry");
	reset(); pages[0][0]=(base+4096)|1; pages[1][32]=0x202; pages[1][33]=0x201;
	expectFailure(VtdPredecessorFailure::ContextPointerInvalid,"invalid IGD context pointer");
	reset(); simpleTree(2);
	expectFailure(VtdPredecessorFailure::UnsupportedOldAw,"unsupported old context AW");
	reset(); simpleTree(); pages[1][33]|=UINT64_C(1)<<24;
	expectFailure(VtdPredecessorFailure::ReservedContextBits,"reserved context bits");
	reset(); simpleTree(); pages[2][0]=(base+8192)|3;
	expectFailure(VtdPredecessorFailure::CycleOrAlias,"cycle/alias in old table tree");
	reset(); simpleTree(); deny=3;
	expectFailure(VtdPredecessorFailure::ReadFailed,"unreadable intermediate table");

	reset(); prefix(); pages[2][0]=(base+12288)|3;
	for (unsigned i=0;i<129;++i) {
		pages[3][i]=(base+(4+i)*4096)|3;
		pages[4+i][0]=UINT64_C(0x400000003);
	}
	expectFailure(VtdPredecessorFailure::TooManyPages,"predecessor table-page budget");

	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	const size_t retained=prior.count;
	reads=0;
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reads==retained);
	pages[2][1]=(base+5*4096)|3;
	reads=0;
	assert(!matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reason==VtdPredecessorFailure::TreeChanged && reads<=retained);
	puts("PASS immutable retained PFN set and exact-table recheck");

	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	pages[4][0]^=2;
	assert(!matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reason==VtdPredecessorFailure::TreeChanged);
	puts("PASS synthetic predecessor reread detects changed bytes");
	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,caps3,&reason));
	deny=3;
	assert(!matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reason==VtdPredecessorFailure::ReadFailed);
	puts("PASS synthetic predecessor reread access failure");

	reset();
	VtdPredecessorCaps invalidCaps{kVtdThree,2,false};
	assert(!snapshotVtdPredecessor(base,39,reader,prior,invalidCaps,&reason));
	assert(reason==VtdPredecessorFailure::InvalidInput && !prior.count && !reads);
	puts("PASS reserved CAP.SLLPS encoding refusal");

	puts("PASS: level-aware predecessor decode matrix; synthetic only; no hardware, physical reads or DMA");
	return 0;
}
