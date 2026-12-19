// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PROBE_POLICY_H
#define RENKU_RUN002_PROBE_POLICY_H
#include "DmaAdmission.h"

namespace n150_copy {
struct VtdSnapshot { uint32_t version, status; uint64_t cap, ecap; };
inline bool stableVtd(VtdSnapshot a, VtdSnapshot b)
{
	const uint32_t major = (a.version >> 4) & 15;
	return a.version == b.version && !(a.version & ~UINT32_C(0xff)) && major
		&& a.status == b.status && a.status != UINT32_MAX
		&& a.cap == b.cap && a.cap != 0 && a.cap != UINT64_MAX
		&& a.ecap == b.ecap && a.ecap != UINT64_MAX;
}
inline bool drhdWindow(uint64_t base, const DmarLayout& layout,
	const DmaRange* protectedMmio, size_t count)
{
	if (!validDmaPage(base) || base < 0x100000 || layout.addressBits < 32
		|| layout.addressBits > 52
		|| base > (UINT64_C(1) << layout.addressBits) - kGpuPage
		|| layout.rangeCount > 16 || (!protectedMmio && count) || count > 8)
		return false;
	for (unsigned i = 0; i < layout.rangeCount; ++i) {
		const auto& r = layout.reserved[i];
		if (!r.bytes || r.start >= kVaLimit || r.bytes > kVaLimit-r.start
			|| intersectsDmaPage(base,r)) return false;
	}
	for (size_t i = 0; i < count; ++i) {
		const auto& r = protectedMmio[i];
		if (!r.bytes || r.start >= kVaLimit || r.bytes > kVaLimit-r.start
			|| intersectsDmaPage(base,r)) return false;
	}
	return true;
}
}
#endif
