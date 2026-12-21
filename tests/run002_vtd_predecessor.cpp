// SPDX-License-Identifier: MIT
// Synthetic, non-hardware VT-d predecessor parser regression suite.
#include "../experiments/run002/VtdPredecessor.h"
#include <assert.h>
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
	reads=0;
	deny=-1;
}

void simpleTree(uint8_t aw=1)
{
	// Root -> context table -> IGD context -> three-level second-level tree.
	pages[0][0]=(base+4096)|1;
	pages[1][32]=(base+8192)|1;
	pages[1][33]=0x200|aw;
	pages[2][0]=(base+12288)|3;
	pages[3][0]=(base+16384)|3;
	pages[4][0]=UINT64_C(0x400000003);
}

void expectSnapshotFailure(VtdPredecessorFailure expected,const char* label,
	uint64_t root=base)
{
	VtdPredecessorFailure got=VtdPredecessorFailure::None;
	assert(!snapshotVtdPredecessor(root,39,reader,prior,kVtdThree,&got));
	assert(prior.count==0 && got==expected);
	printf("PASS synthetic predecessor refusal: %s\n",label);
}
}

int main()
{
	VtdPredecessorFailure reason=VtdPredecessorFailure::None;

	// Empty, valid root remains a one-page immutable predecessor.
	reset();
	assert(snapshotVtdPredecessor(base,39,reader,prior,kVtdThree,&reason));
	assert(prior.count==1 && prior.pages[0].physical==base);
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	puts("PASS synthetic empty legacy root and unchanged re-read");

	// Normal three-level IGD-only tree.
	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,kVtdThree,&reason));
	assert(prior.count==5 && prior.contains(base+16384));
	assert(matchVtdPredecessor(prior,reader,scratch,&reason));
	puts("PASS synthetic three-level IGD predecessor and dependency snapshot");

	// Every independent refusal remains distinguishable.
	reset();
	expectSnapshotFailure(VtdPredecessorFailure::InvalidInput,"zero root address",0);
	reset();
	assert(!snapshotVtdPredecessor(base,38,reader,prior,kVtdThree,&reason));
	assert(reason==VtdPredecessorFailure::InvalidInput);
	puts("PASS synthetic host-address width below supported minimum");
	reset(); deny=0;
	expectSnapshotFailure(VtdPredecessorFailure::ReadFailed,"root page read failure");
	reset(); pages[0][0]=(base+1)|1;
	expectSnapshotFailure(VtdPredecessorFailure::InvalidPage,"unaligned child page");
	reset(); pages[0][2]=(base+4096)|1;
	expectSnapshotFailure(VtdPredecessorFailure::RootForeignEntry,"foreign root entry");
	reset(); pages[0][0]=(base+4096);
	expectSnapshotFailure(VtdPredecessorFailure::RootPointerInvalid,"root pointer without present");
	reset(); pages[0][0]=(base+4096)|1; pages[1][0]=1;
	expectSnapshotFailure(VtdPredecessorFailure::ContextForeignEntry,"foreign context entry");
	reset(); pages[0][0]=(base+4096)|1; pages[1][32]=0x202; pages[1][33]=0x201;
	expectSnapshotFailure(VtdPredecessorFailure::ContextPointerInvalid,"invalid IGD context pointer");
	reset(); simpleTree(2);
	expectSnapshotFailure(VtdPredecessorFailure::UnsupportedOldAw,"unsupported old context AW");
	reset(); simpleTree(); pages[1][33]|=UINT64_C(1)<<24;
	expectSnapshotFailure(VtdPredecessorFailure::ReservedContextBits,"reserved context bits");
	reset(); simpleTree(); pages[2][0]=(base+12288)|0x83;
	expectSnapshotFailure(VtdPredecessorFailure::LargePage,"large page in legacy walk");
	reset(); simpleTree(); pages[2][0]=UINT64_C(0x400000000)|0x9;
	expectSnapshotFailure(VtdPredecessorFailure::InvalidEntry,"unsupported second-level entry form");
	reset(); simpleTree(); pages[2][0]=(base+8192)|3;
	expectSnapshotFailure(VtdPredecessorFailure::CycleOrAlias,"cycle/alias in old table tree");

	// Exactly the fixed maximum is accepted; one extra page is rejected.
	reset();
	pages[0][0]=(base+4096)|1;
	pages[1][32]=(base+8192)|1;
	pages[1][33]=0x201;
	pages[2][0]=(base+12288)|3;
	for (unsigned i=0;i<129;++i) {
		pages[3][i]=(base+(4+i)*4096)|3;
		pages[4+i][0]=UINT64_C(0x400000003);
	}
	VtdPredecessorFailure limitReason=VtdPredecessorFailure::None;
	assert(!snapshotVtdPredecessor(base,39,reader,prior,kVtdThree,&limitReason));
	assert(limitReason==VtdPredecessorFailure::TooManyPages && prior.count==0);
	puts("PASS synthetic predecessor maximum-page limit");

	// Stable snapshot must be revalidated and reject byte changes.
	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,kVtdThree,&reason));
	pages[4][0]^=2;
	assert(!matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reason==VtdPredecessorFailure::TreeChanged);
	puts("PASS synthetic predecessor reread detects changed bytes");

	// A second-read access failure is distinct from changed contents.
	reset(); simpleTree();
	assert(snapshotVtdPredecessor(base,39,reader,prior,kVtdThree,&reason));
	deny=3;
	assert(!matchVtdPredecessor(prior,reader,scratch,&reason));
	assert(reason==VtdPredecessorFailure::ReadFailed);
	puts("PASS synthetic predecessor reread access failure");

	puts("PASS: typed predecessor refusal matrix; no hardware, physical table reads or DMA");
	return 0;
}
