// SPDX-License-Identifier: MIT
#include "../experiments/run002/VtdReservedRange.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	constexpr DmaRange r{0x800000,68u<<20};
	size_t seen=0;
	assert(vtdRangeExcluded(r,kVaLimit,[&](uint64_t pa){
		assert(pa==r.start+(seen++)*kGpuPage); return true;
	}));
	assert(seen==17408);
	const uint64_t holes[]{r.start,r.start+r.bytes/2,r.start+r.bytes-kGpuPage};
	for (const auto hole:holes) {
		seen=0;
		assert(!vtdRangeExcluded(r,kVaLimit,[&](uint64_t pa){++seen;return pa!=hole;}));
		assert(seen==(hole-r.start)/kGpuPage+1);
	}
	const DmaRange invalid[]{{0,4096},{0x2001,4096},{0x2000,0},{0x2000,1ULL<<31},
		{kVaLimit-4096,8192}};
	for (auto bad:invalid)
		assert(!vtdRangeExcluded(bad,kVaLimit,[](uint64_t){assert(false); return true;}));
	puts("PASS: native reservation policy checks 17408 pages and rejects an interior allocator page");
}
