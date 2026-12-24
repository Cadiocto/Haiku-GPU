// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/NativeCachePolicy.h"
#include <cassert>
using n150_copy::BcsCacheWords;
using n150_copy::kInvalidBcsPat;
using n150_copy::leafEntry;
constexpr BcsCacheWords gen12{0x05,{3,1,2,0},0x00100030};
constexpr BcsCacheWords firmware{0x31,{3,3,3,3},0x00170013};
constexpr BcsCacheWords unstable{0x05,{3,1,1,0},0x00100030};
constexpr BcsCacheWords badMocs{0x31,{3,1,2,0},0x00100030};
constexpr BcsCacheWords badPat{0x05,{3,3,2,0},0x00100030};
constexpr BcsCacheWords badL3{0x05,{3,1,2,0},0x00170013};
int main()
{
	assert(gen12.fixedPolicy());
	assert(gen12.select(gen12)==3);
	assert(gen12.usable(3) && !gen12.usable(1) && !gen12.usable(0));
	assert(gen12.select(unstable)==kInvalidBcsPat);
	assert(firmware.select(firmware)==kInvalidBcsPat);
	assert(badMocs.select(gen12)==kInvalidBcsPat);
	assert(badPat.select(gen12)==kInvalidBcsPat);
	assert(badL3.select(gen12)==kInvalidBcsPat);

	// Gen12 PPGTT PAT index bits are distributed across PTE[3], PTE[4]
	// and PTE[7], as defined by i915 intel_gtt.h / gen8_ppgtt.c.
	for (unsigned pat=0;pat<4;++pat) {
		const uint64_t pte=leafEntry(UINT64_C(0x2000),pat,true);
		const unsigned decoded=unsigned((pte>>3)&1)
			| (unsigned((pte>>4)&1)<<1) | (unsigned((pte>>7)&1)<<2);
		assert(decoded==pat);
		assert((pte&UINT64_C(0x2000))==UINT64_C(0x2000));
		assert((pte&3)==3); // present + writable
		assert((pte&UINT64_C(0x10))==((pat&2)?UINT64_C(0x10):0));
		assert((pte&UINT64_C(0x80))==((pat&4)?UINT64_C(0x80):0));
	}
}
