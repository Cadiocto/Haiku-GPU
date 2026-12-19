// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PROBE_DMAR_H
#define RENKU_RUN002_PROBE_DMAR_H
#include "N150DmarProfile.h"
#include "Run002Report.h"

namespace n150_copy {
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
	DmarLayout layout{};
	if (b[8] == 2) {
		if (report.revision != 0 || !observedDmarProfile(b,n))
			return N150_DMAR_PROFILE;
		// Preserve malformed-layout classification before checking board
		// policy, including bad RMRR and duplicate remapper addresses.
		if (!dmar_detail::decodeLayout(b,n,layout,2)) return N150_DMAR_LAYOUT;
		if (!decodeN150DmarV2(b,n,report.revision,layout)) return N150_DMAR_PROFILE;
	} else if (!decodeDmar(b,n,layout))
		return N150_DMAR_LAYOUT;
	output = layout;
	return N150_DMAR_OK;
}
} // namespace n150_copy
#endif
