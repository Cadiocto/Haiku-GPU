// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PROBE_DMAR_H
#define RENKU_RUN002_PROBE_DMAR_H
#include "DmarLayout.h"
#include "Run002Report.h"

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

// Success provides an inventory only. All existing scope, protected-region,
// non-RAM and stability checks still apply before live read-only observations.
inline n150_dmar_stage decodeProbeDmar(const uint8_t* b, size_t n, size_t capacity,
	n150_probe_report& report, DmarLayout& output)
{
	if (!b || n < 48 || n > capacity || n > 4096)
		return N150_DMAR_LENGTH;
	report.dmarLength = uint32_t(n);
	report.dmarRevision = b[8];
	report.dmarFlags = b[37];
	report.dmarHeaderChecksum = b[9];
	if (readLE(b,4) != 0x52414d44) return N150_DMAR_SIGNATURE;
	if (readLE(b + 4,4) != n) return N150_DMAR_LENGTH;
	uint8_t sum = 0;
	for (size_t i = 0; i < n; ++i) sum += b[i];
	if (sum) return N150_DMAR_CHECKSUM;
	if (b[8] != 1 && b[8] != 2) return N150_DMAR_REVISION;
	if (b[8] == 2 && (report.revision != 0 || !observedDmarProfile(b,n)))
		return N150_DMAR_PROFILE;
	DmarLayout layout{};
	if (!dmar_detail::decodeLayout(b,n,layout,b[8]))
		return N150_DMAR_LAYOUT;
	if (b[8] == 2 && (layout.unitCount != 2 || layout.rangeCount != 1
		|| !layout.units[0].endpointN150 || !layout.units[1].includeAll))
		return N150_DMAR_PROFILE;
	output = layout;
	return N150_DMAR_OK;
}
} // namespace n150_copy
#endif
