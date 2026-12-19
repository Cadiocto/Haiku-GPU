// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_DMAR_PROFILE_H
#define RENKU_RUN002_DMAR_PROFILE_H
#include "DmarLayout.h"

namespace n150_copy {
// Limit revision 2 to the firmware structure observed for this board.
// The owner capture is a regression input only. Read all addresses from
// the current, validated snapshot. Do not infer address or DMA ownership.
inline bool observedDmarProfile(const uint8_t* b, size_t n)
{
	if (!b || n != 136 || b[36] != 38 || b[37] != 5)
		return false;
	const char oem[] = "INTEL EDK2    ";
	for (size_t i = 0; i < sizeof(oem) - 1; ++i)
		if (b[10 + i] != uint8_t(oem[i])) return false;
	// Explicit GPU DRHD, segment-wide DRHD (IOAPIC and HPET), GPU RMRR.
	// Only the documented 4 KiB register window is supported here.
	const auto record = [b](size_t at, unsigned type, unsigned length, unsigned flags) {
		return readLE(b + at,2) == type && readLE(b + at + 2,2) == length
			&& b[at + 4] == flags && b[at + 5] == 0 && readLE(b + at + 6,2) == 0;
	};
	const auto gpu = [b](size_t at) {
		return b[at] == 1 && b[at + 1] == 8 && readLE(b + at + 2,4) == 0
			&& b[at + 6] == 2 && b[at + 7] == 0;
	};
	return record(48,0,24,0) && gpu(64) && record(72,0,32,1)
		&& b[88] == 3 && b[89] == 8 && b[96] == 4 && b[97] == 8
		&& record(104,1,32,0) && gpu(128);
}

// Board-qualified parser reusable by the native owner, not a generic
// relaxation of the DMAR revision and not evidence of live ownership.
inline bool decodeN150DmarV2(const uint8_t* b, size_t n, unsigned stepping,
	DmarLayout& output)
{
	if (stepping != 0 || !observedDmarProfile(b,n)) return false;
	DmarLayout d{};
	if (!dmar_detail::decodeLayout(b,n,d,2)
		|| d.unitCount != 2 || d.rangeCount != 1
		|| !d.units[0].endpointN150 || d.units[0].includeAll
		|| d.units[1].endpointN150 || !d.units[1].includeAll)
		return false;
	output = d;
	return true;
}
} // namespace n150_copy
#endif
