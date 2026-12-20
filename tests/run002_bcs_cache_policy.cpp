// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/NativeCachePolicy.h"
#include <cassert>
using n150_copy::BcsCacheWords;
using n150_copy::kInvalidBcsPat;
constexpr BcsCacheWords i915{5,{3,1,2,0},0x00100000};
constexpr BcsCacheWords firmware{5,{3,0,2,3},0x00100000};
constexpr BcsCacheWords unstable{5,{3,2,2,3},0x00100000};
constexpr BcsCacheWords unsafeMocs{4,{3,0,2,3},0x00100000};
constexpr BcsCacheWords unsafeGgtt{5,{0,0,2,3},0x00100000};
int main()
{
	assert(i915.select(i915)==3);
	assert(firmware.select(firmware)==1);
	assert(firmware.select(unstable)==kInvalidBcsPat);
	assert(firmware.select(unsafeMocs)==kInvalidBcsPat);
	assert(firmware.select(unsafeGgtt)==kInvalidBcsPat);
	assert(firmware.usable(1) && !firmware.usable(3) && !firmware.usable(0));
}
