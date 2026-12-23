// SPDX-License-Identifier: MIT
// Optional preflight for the platform provider. Read-only. Coverage is not a
// grant: it establishes neither table ownership nor requester quiescence.
#ifndef N150_BOOT_RESERVATION_CHECK_H
#define N150_BOOT_RESERVATION_CHECK_H
#include <boot/n150_efi_reservations.h>
#include <boot_item.h>
#include "NativeScanout.h"
#include "VtdMapPlan.h"
#include "DmarLayout.h"

namespace n150_copy {
enum class BootCoverage {
	Missing, Invalid, WrongScope, DeviceOverlap, RmrrMissing, ScanoutMissing,
	BadScanout, PriorRootMissing, PriorRootOverlap, CoveredOnly
};

// 'prior' is the retained, validated legacy RTADDR page, not a user address.
// 'd' must already have been decoded by decodeN150DmarV2 on this boot.
inline BootCoverage bootCoverage(const DmarLayout& d, const NativeScanoutInfo& scan,
	uint64_t prior)
{
	size_t size = 0;
	const void* item = get_boot_item(N150_EFI_INVENTORY_ITEM, &size);
	if (!item)
		return BootCoverage::Missing;
	if (size != sizeof(n150_efi::Inventory)
		|| reinterpret_cast<uintptr_t>(item) % alignof(n150_efi::Inventory))
		return BootCoverage::Invalid;
	const auto& map = *static_cast<const n150_efi::Inventory*>(item);
	if (!n150_efi::valid(map))
		return BootCoverage::Invalid;
	if (d.addressBits != 39 || d.unitCount != 2 || d.rangeCount != 1
		|| d.units[0].segment || !d.units[0].endpointN150 || d.units[0].includeAll
		|| d.units[1].segment || d.units[1].endpointN150 || !d.units[1].includeAll
		|| d.units[0].ambiguousScope || d.units[1].ambiguousScope)
		return BootCoverage::WrongScope;
	const DmaRange isolated[] = {scan.bar0, scan.bar2, scan.ecam,
		{d.units[0].mmio, kGpuPage}, {d.units[1].mmio, kGpuPage}};
	const DmaRange root{prior, kGpuPage};
	const auto rmrr = d.reserved[0];
	if (!vtdRange(root, kVaLimit) || !vtdRange(rmrr, kVaLimit)
		|| !vtdRange(scan.stolen, kVaLimit))
		return BootCoverage::Invalid;
	for (size_t i = 0; i < sizeof(isolated)/sizeof(isolated[0]); ++i) {
		const DmaRange r = isolated[i];
		if (!vtdRange(r, kVaLimit) || vtdOverlap(r, rmrr) || vtdOverlap(r, scan.stolen))
			return BootCoverage::DeviceOverlap;
		if (vtdOverlap(r, root))
			return BootCoverage::PriorRootOverlap;
		for (size_t j = 0; j < i; ++j)
			if (vtdOverlap(r, isolated[j])) return BootCoverage::DeviceOverlap;
	}
	if (vtdOverlap(root, rmrr) || vtdOverlap(root, scan.stolen))
		return BootCoverage::PriorRootOverlap;
	const auto reservedOrNvs = [&](DmaRange r) {
		return n150_efi::isReservedOrNvs(map, r.start, r.bytes);
	};
	if (!reservedOrNvs(rmrr)) return BootCoverage::RmrrMissing;
	if (!n150_efi::isPredecessorCandidate(map, root.start, root.bytes))
		return BootCoverage::PriorRootMissing;
	const auto& backing = scan.backing;
	constexpr uint64_t frameBytes = uint64_t(kScanoutPages) * kGpuPage;
	if (!backing.runs || backing.runs > kScanoutRuns || backing.pages != kScanoutPages
		|| !ggttSpan(scan.active) || scan.active.bytes != frameBytes
		|| (scan.active.offset & (kGpuPage-1)) || scan.bar2.bytes < frameBytes
		|| scan.active.offset > scan.bar2.bytes - frameBytes)
		return BootCoverage::BadScanout;
	uint64_t left = frameBytes;
	for (unsigned i = 0; i < backing.runs; ++i) {
		const auto r = backing.physical[i];
		if (!vtdRange(r, kVaLimit) || r.bytes > left || r.start < scan.stolen.start
			|| r.start + r.bytes > scan.stolen.start + scan.stolen.bytes)
			return BootCoverage::BadScanout;
		for (unsigned j = 0; j < i; ++j)
			if (vtdOverlap(r, backing.physical[j])) return BootCoverage::BadScanout;
		for (const auto& device : isolated)
			if (vtdOverlap(r, device)) return BootCoverage::DeviceOverlap;
		if (vtdOverlap(root, r)) return BootCoverage::PriorRootOverlap;
		if (!reservedOrNvs(r)) return BootCoverage::ScanoutMissing;
		left -= r.bytes;
	}
	return left ? BootCoverage::BadScanout : BootCoverage::CoveredOnly;
}
}
#endif
