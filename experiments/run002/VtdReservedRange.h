// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_RESERVED_RANGE_H
#define RENKU_RUN002_VTD_RESERVED_RANGE_H
#include "VtdMapPlan.h"
namespace n150_copy {
// All pages must be excluded from the allocator; checking the two endpoints
// of a firmware reservation cannot catch an allocatable page in its interior.
// This is an ownership precondition, not firmware/engine custody.
// The 1 GiB limit bounds a single verification against corrupt metadata.
template<class Excluded>
inline bool vtdRangeExcluded(DmaRange r,uint64_t limit,const Excluded& excluded)
{
	if (!vtdRange(r,limit) || r.bytes>(UINT64_C(1)<<30)) return false;
	const uint64_t end=r.start+r.bytes;
	for (uint64_t pa=r.start;pa<end;pa+=kGpuPage)
		if (!excluded(pa)) return false;
	return true;
}
}
#endif
