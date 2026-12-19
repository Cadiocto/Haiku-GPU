// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_SCANOUT_GGTT_H
#define RENKU_RUN002_SCANOUT_GGTT_H
#include "PrivatePpgtt.h"

namespace n150_copy {
constexpr unsigned kScanoutPages = (4800*1920)/4096;
constexpr unsigned kScanoutRuns = 58;
constexpr uint64_t kGen12GttOffset = UINT64_C(8) << 20;
constexpr uint64_t kGen12BarBytes = UINT64_C(16) << 20;

enum class ScanoutRead : uint32_t {
	NotRun, NeedsIdentitySnapshot, UnqualifiedPci, UnsupportedWindow, MapFailed,
	Unstable, UnsupportedPte, Alias, Fragmented, Observed
};
struct ScanoutWindow {
	uint64_t mmio, bytes;
	unsigned firstEntry, tableKiB;
};
struct ScanoutInventory {
	unsigned pages, runs;
	DmaRange physical[kScanoutRuns];
};

inline bool scanoutWindow(DmaRange regs,DmaRange aperture,uint64_t fb,
	uint32_t ggc,ScanoutWindow& out)
{
	// Intel i915 v6.6 intel_ggtt.c: Gen8+ BAR0/GGTT window and GGMS
	// size; include/drm/i915_drm.h: GGC PCI offset and fields.
	const unsigned ggms = (ggc >> 6) & 3;
	const uint64_t bytes = (UINT64_C(1) << ggms) << 20;
	const uint64_t frame = kScanoutPages*kGpuPage;
	if (!ggms || ggc >= 0xffff || !regs.start || (regs.start & (kGen12BarBytes-1))
		|| regs.bytes != kGen12BarBytes || regs.start >= kVaLimit
		|| regs.bytes > kVaLimit-regs.start || !aperture.start
		|| aperture.bytes < frame || aperture.start >= kVaLimit
		|| aperture.bytes > kVaLimit-aperture.start
		|| fb < aperture.start || fb-aperture.start > aperture.bytes-frame
		|| (fb-aperture.start) % kGpuPage) return false;
	const uint64_t idx = (fb-aperture.start)/kGpuPage;
	const uint64_t end = (idx+kScanoutPages)*8;
	const uint64_t start = (idx*8) & ~(kGpuPage-1);
	const uint64_t upper = (end+kGpuPage-1) & ~(kGpuPage-1);
	if (end > bytes || upper > bytes || upper <= start) return false;
	out = {regs.start+kGen12GttOffset+start,upper-start,unsigned((idx*8-start)/8),
		unsigned(bytes/1024)};
	return true;
}

// The input must be read twice under the same isolation, not derived from
// BAR2 CPU addresses. Only ordinary present, identity-addressed host pages
// are accepted here. Any unmanaged encoding leaves the proof unavailable.
inline ScanoutRead collectScanout(const uint64_t* entries,unsigned count,
	ScanoutInventory& out)
{
	ScanoutInventory tmp{};
	if (!entries || count != kScanoutPages) return ScanoutRead::UnsupportedWindow;
	for (unsigned i = 0; i < count; ++i) {
		const uint64_t word = entries[i], at = word & ~(kGpuPage-1);
		if ((word & (kGpuPage-1)) != 1 || !validDmaPage(at))
			return ScanoutRead::UnsupportedPte;
		for (unsigned j = 0; j < tmp.runs; ++j)
			if (intersectsDmaPage(at,tmp.physical[j])) return ScanoutRead::Alias;
		if (tmp.runs && at == tmp.physical[tmp.runs-1].start+tmp.physical[tmp.runs-1].bytes)
			tmp.physical[tmp.runs-1].bytes += kGpuPage;
		else {
			if (tmp.runs == kScanoutRuns) return ScanoutRead::Fragmented;
			tmp.physical[tmp.runs++] = {at,kGpuPage};
		}
		++tmp.pages;
	}
	out = tmp;
	return ScanoutRead::Observed;
}

} // namespace n150_copy
#endif
