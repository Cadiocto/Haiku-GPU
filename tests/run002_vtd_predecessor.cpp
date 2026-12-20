// SPDX-License-Identifier: MIT
#include "../experiments/run002/VtdPredecessor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace n150_copy;

namespace {
constexpr uint64_t base=0x800000;
uint64_t pages[5][512]{},scratch[512]{};
size_t readCount;
int deny=-1;
bool read(void*,uint64_t pa,uint64_t* dst)
{
	if (pa<base || (pa-base)/4096>=5 || (pa&4095)) return false;
	const auto i=(pa-base)/4096;
	++readCount;
	if (int(i)==deny) return false;
	memcpy(dst,pages[i],4096);
	return true;
}
VtdPredecessor old;
}
int main()
{
	const VtdOldRead reader{nullptr,read};
	assert(snapshotVtdPredecessor(base,39,reader,old) && old.count==1 && readCount==1);
	pages[0][0]=(base+4096)|1;
	pages[1][32]=(base+8192)|1;
	pages[1][33]=0x201;
	pages[2][0]=(base+12288)|3;
	pages[3][0]=(base+16384)|3;
	pages[4][3]=0x400000003;
	assert(snapshotVtdPredecessor(base,39,reader,old) && old.count==5);
	assert(old.contains(base+16384) && !old.contains(0x400000000));
	assert(matchVtdPredecessor(old,reader,scratch));
	pages[4][3]^=2;
	assert(!matchVtdPredecessor(old,reader,scratch));
	pages[4][3]^=2;
	for (deny=0;deny<5;++deny)
		assert(!snapshotVtdPredecessor(base,39,reader,old) && old.count==0);
	deny=-1;
	pages[0][2]=(base+4096)|1;
	assert(!snapshotVtdPredecessor(base,39,reader,old));
	pages[0][2]=0;
	pages[1][33]=0x202;
	assert(!snapshotVtdPredecessor(base,39,reader,old));
	pages[1][33]=0x201;
	pages[2][0]=base|3;
	assert(!snapshotVtdPredecessor(base,39,reader,old));
	pages[2][0]=(base+12288)|3;
	pages[3][0]=(base+16384)|0x83;
	assert(!snapshotVtdPredecessor(base,39,reader,old));
	puts("PASS: dormant exact IGD legacy predecessor, five retained dependencies, drift/cycle/huge/foreign rejection");
}
