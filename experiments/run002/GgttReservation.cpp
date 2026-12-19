// SPDX-License-Identifier: MIT
#include "GgttReservation.h"

namespace n150_copy {
bool GgttReservation::current(const Slot& slot, uint64_t expected)
{
	uint64_t actual = 0;
	return fIo.held(fIo.cookie) && fIo.read(fIo.cookie,slot.offset,actual)
		&& actual == expected && fIo.held(fIo.cookie);
}

GgttInstall GgttReservation::install(const GgttPlan& plan, GgttSpan scanout,
	const GgttSpan* forbidden, size_t count, const uint64_t (&entries)[7])
{
	if (fAttempted) return GgttInstall::CleanupRequired;
	if (!fIo.held || !fIo.read || !fIo.write || !fIo.invalidate
		|| !ggttSpan(scanout) || (!forbidden && count) || count > 64)
		return GgttInstall::Refused;
	// Only the qualified ADL-N ordinary system-memory encoding. A call
	// cannot deliberately install duplicate backing or hidden local/PAT bits.
	for (unsigned i=0;i<7;++i) {
		if ((entries[i] & (kGpuPage-1))!=1 || !validDmaPage(entries[i] & ~(kGpuPage-1)))
			return GgttInstall::Refused;
		for (unsigned j=0;j<i;++j)
			if (entries[i]==entries[j]) return GgttInstall::Refused;
	}
	for (size_t i = 0; i < count; ++i)
		if (!ggttSpan(forbidden[i])) return GgttInstall::Refused;
	const GgttSpan spans[] = {plan.ring,plan.hwsp,plan.evidence,plan.context};
	unsigned n = 0;
	for (unsigned i = 0; i < 4; ++i) {
		const auto& s = spans[i];
		const unsigned pages = i == 3 ? 4 : 1;
		if (!ggttSpan(s) || !s.offset || (s.offset & (kGpuPage-1))
			|| s.bytes != pages*kGpuPage || overlaps(s,scanout)) return GgttInstall::Refused;
		for (unsigned j = 0; j < i; ++j)
			if (overlaps(s,spans[j])) return GgttInstall::Refused;
		for (size_t j = 0; j < count; ++j)
			if (overlaps(s,forbidden[j])) return GgttInstall::Refused;
		for (unsigned j = 0; j < pages; ++j,++n) {
			uint64_t old = 0;
			const uint64_t offset = s.offset + j*kGpuPage;
			if (!(entries[n] & 1) || !fIo.held(fIo.cookie)
				|| !fIo.read(fIo.cookie,offset,old) || (old & 1) || (fRequireZero && old))
				return GgttInstall::Refused;
			fSlots[n] = {offset,old,entries[n]};
		}
	}
	for (const auto& slot : fSlots)
		if (!current(slot,slot.original)) return GgttInstall::Refused;
	for (const auto& slot : fSlots) {
		if (!current(slot,slot.original))
			return fAttempted ? GgttInstall::CleanupRequired : GgttInstall::Refused;
		++fAttempted; // A false/error write may have mutated the hardware.
		if (!fIo.write(fIo.cookie,slot.offset,slot.staged)
			|| !current(slot,slot.staged)) return GgttInstall::CleanupRequired;
	}
	if (!fIo.held(fIo.cookie) || !fIo.invalidate(fIo.cookie))
		return GgttInstall::CleanupRequired;
	for (const auto& slot : fSlots)
		if (!current(slot,slot.staged)) return GgttInstall::CleanupRequired;
	return GgttInstall::Installed;
}

bool GgttReservation::restore()
{
	if (!fAttempted) return true;
	for (unsigned i = fAttempted; i; --i) {
		const auto& slot = fSlots[i-1];
		uint64_t actual = 0;
		if (!fIo.held(fIo.cookie) || !fIo.read(fIo.cookie,slot.offset,actual)
			|| !fIo.held(fIo.cookie)) return false;
		if (actual == slot.original) continue; // already restored, or write never reached PTE
		// An unrelated/uncertain value is never overwritten.
		if (actual != slot.staged || !fIo.write(fIo.cookie,slot.offset,slot.original)
			|| !current(slot,slot.original)) return false;
	}
	if (!fIo.held(fIo.cookie) || !fIo.invalidate(fIo.cookie)) return false;
	for (unsigned i = 0; i < fAttempted; ++i)
		if (!current(fSlots[i],fSlots[i].original)) return false;
	fAttempted = 0;
	return true;
}
} // namespace n150_copy
