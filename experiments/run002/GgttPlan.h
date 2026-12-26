// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_GGTT_PLAN_H
#define RENKU_N150_GGTT_PLAN_H
#include "BcsRing.h"
#if __has_include("owner/ScanoutGate.h")
# include "owner/ScanoutGate.h"
#else
# include "ScanoutGate.h"
#endif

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
// claimable in this generation, irrespective of residual bits. Scans at most 4096 slots. No PTE becomes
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
// Only the cold display owner may supply these operations. The array
// carries indices, never CPU pointers or firmware-supplied physical bases.
constexpr uint64_t kLeaseWindow=UINT64_C(2)<<20;
struct GgttOffer {
	uint64_t epoch=0;
	uint16_t count=0, index[8]{};
	uint32_t remainingUs=0; // kernel's final sample, relative to the fixed search deadline
	uint64_t until=0,serial=0;
	uint16_t slots[7]{};
	unsigned inventory=0,eligible=0;
	const char* allocation=nullptr;
    uint64_t original[7]{};
    n150_va_scan scan{};
};
static_assert(__builtin_offsetof(GgttOffer,remainingUs)==28);
static_assert(__builtin_offsetof(GgttOffer,until)==32);
inline bool sameSpan(GgttSpan x,GgttSpan y)
{
	return x.offset==y.offset && x.bytes==y.bytes;
}
inline bool sameGgttPlan(const GgttPlan& x,const GgttPlan& y)
{
	return sameSpan(x.context,y.context) && sameSpan(x.ring,y.ring)
		&& sameSpan(x.hwsp,y.hwsp) && sameSpan(x.evidence,y.evidence);
}
inline bool validOffer(const GgttOffer& o,uint64_t epoch,GgttSpan limit,GgttSpan active)
{
	if (!epoch || epoch!=o.epoch || !o.count || o.count>8 || !ggttSpan(limit)
		|| limit.bytes!=kLeaseWindow || limit.offset%kLeaseWindow
		|| limit.offset>=(UINT64_C(1)<<30) || !ggttSpan(active)) return false;
	if (o.allocation) {
		const auto& a=o.scan;
        unsigned reused=0;
        for (auto v:o.original) if (v) ++reused;
        if (a.replaced!=reused || a.unavailable || a.unstable || !o.inventory
            || a.guard!=o.inventory/512 || a.zero>o.inventory || a.present>o.inventory
            || a.invalid>o.inventory || a.excluded>o.inventory
            || a.zero+a.invalid+a.present!=o.inventory
            || a.excluded+o.eligible+a.guard!=o.inventory || a.finalFree>511
            || a.finalFree<7 || a.finalSpan<4 || a.finalSpan>a.finalFree
            || a.finalFree>o.eligible || o.eligible-a.finalFree>(o.inventory/512-1)*384
            || reused>a.invalid || a.maxRepeat>o.inventory || a.repeated>=o.inventory)
            return false;
        if (!o.serial || o.count!=1 || o.eligible<7 || o.eligible>o.inventory
			|| o.index[0]<8 || o.index[0]*kLeaseWindow>=limit.offset
			|| o.inventory%512 || o.inventory/512>unsigned(o.index[0])-7
			|| o.eligible>(o.inventory/512-1)*384+511
			|| !o.remainingUs || o.remainingUs>400000 || o.until<=o.remainingUs
			|| o.until>uint64_t(INT64_MAX)) return false;
		for (unsigned i=0;i<7;++i) {
			if ((o.original[i]&3) || o.slots[i]>=511 || (i>3 && o.slots[i]!=o.slots[3]+i-3)) return false;
			for (unsigned j=0;j<i;++j) if (o.slots[j]==o.slots[i]) return false;
		}
	}
	for (unsigned i=0;i<o.count;++i) {
		const GgttSpan w{o.index[i]*kLeaseWindow,kLeaseWindow};
		if (o.index[i]<8 || w.offset>limit.offset || overlaps(w,active)
			|| (i && o.index[i]>=o.index[i-1])) return false;
	}
	return true;
}
// Private operations shared in the offscreen driver, never in the
// platform contract, probe or report ABI.
struct GgttProvider {
	bool (*offer)(uint64_t,uint64_t,uint32_t,GgttSpan,GgttSpan,GgttOffer&);
	int32_t (*map)(uint64_t,GgttSpan,uint64_t,void**);
	bool (*claim)(uint64_t,GgttSpan,GgttSpan,const GgttPlan&);
	bool (*holds)(uint64_t,GgttSpan,const GgttPlan&);
	int32_t (*detach)(uint64_t,int32_t)=nullptr;
    bool (*neighbours)(uint64_t)=nullptr;
};
} // namespace n150_copy
#endif
