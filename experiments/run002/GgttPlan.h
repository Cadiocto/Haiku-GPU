// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_GGTT_PLAN_H
#define RENKU_N150_GGTT_PLAN_H
#include "BcsRing.h"

namespace n150_copy {
struct GgttSpan {
	uint64_t offset;
	uint64_t bytes;
};
struct GgttPlan {
	GgttSpan ring, hwsp, evidence, context;
};

inline bool ggttSpan(GgttSpan span)
{
	const uint64_t limit = UINT64_C(1) << 32;
	return span.bytes && span.offset < limit && span.bytes <= limit - span.offset;
}

inline bool overlaps(GgttSpan a, GgttSpan b)
{
	return a.offset < b.offset + b.bytes && b.offset < a.offset + a.bytes;
}

// Plan requires a kernel-owned whitelist within a lock-stable GGTT snapshot.
// clear[] is true only for PTE slots that the GGTT owner proved invalid and
// claimable in this generation. Scans at most 4096 slots. No PTE becomes
// reserved just because this function returns a plan.
inline bool planGgtt(GgttSpan allowed, GgttSpan scanout,
	const GgttSpan* reserved, size_t count, const bool* clear,
	size_t pageCount, GgttPlan& out)
{
	if (!ggttSpan(allowed) || !ggttSpan(scanout) || !allowed.offset
		|| (allowed.offset | allowed.bytes) & (kGpuPage - 1)
		|| allowed.bytes / kGpuPage != pageCount || pageCount > 4096 || pageCount < 7
		|| !clear || (!reserved && count) || count > 64)
		return false;
	for (unsigned i = 0; i < count; i++) {
		if (!ggttSpan(reserved[i])) return false;
	}
	GgttSpan selected[4]{};
	const unsigned lengths[] = {4, 1, 1, 1}; // contiguous context first.
	for (unsigned role = 0; role < 4; role++) {
		const unsigned need = lengths[role];
		bool found = false;
		for (size_t i = 0; i + need <= pageCount; i++) {
			const GgttSpan candidate{allowed.offset + i * kGpuPage, need * kGpuPage};
			if (overlaps(candidate, scanout)) continue;
			bool blocked = false;
			for (unsigned p = 0; p < need; p++)
				blocked |= !clear[i + p];
			for (unsigned j = 0; j < count; j++)
				blocked |= overlaps(candidate, reserved[j]);
			for (unsigned j = 0; j < role; j++)
				blocked |= overlaps(candidate, selected[j]);
			if (blocked) continue;
			selected[role] = candidate;
			found = true;
			break;
		}
		if (!found) return false;
	}
	out = {selected[1], selected[2], selected[3], selected[0]};
	return true;
}
} // namespace n150_copy
#endif
