// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_SECOND_LEVEL_H
#define RENKU_RUN002_VTD_SECOND_LEVEL_H
#include "PrivatePpgtt.h"

namespace n150_copy {
enum class VtdAccess : uint8_t { Read=1, ReadWrite=3 };
struct VtdSlMap {
	uint64_t iova;
	uint64_t physical;
	VtdAccess access;
};
struct VtdSlPage {
	uint64_t* cpu;
	uint64_t physical; // a VT-d page-table pointer is a host PA, NOT a GPU IOVA
};
struct VtdSlImage {
	uint64_t rootPhysical=0;
	size_t used=0;
};
// Detached 39-bit legacy second-level image, 4KiB pages only. Caller owns
// scrubbed, pinned RAM; no MMIO, root/context installation or IOTLB invalidation.
// It is illegal to use this builder on pages ever visible to a walking device.
// No automatic identity ranges. The owner must explicitly inventory/map all
// preserved firmware and display ranges before installing an image.
inline bool buildVtdSecondLevel(const VtdSlPage* pages,size_t n,
	const VtdSlMap* maps,size_t m,unsigned hostBits,VtdSlImage& out)
{
	constexpr size_t maxPages=128;
	constexpr size_t maxMaps=4096;
	if (!pages || !maps || n<3 || n>maxPages || !m || m>maxMaps
		|| hostBits<39 || hostBits>52 || out.rootPhysical || out.used) return false;
	const uint64_t hostLimit=UINT64_C(1)<<hostBits;
	const auto page=[&](uint64_t pa) { return pa && pa<hostLimit && !(pa&4095); };
	// Validate the full arena and leaf list before touching any CPU memory.
	for (size_t i=0;i<n;++i) {
		const auto ptr=reinterpret_cast<uintptr_t>(pages[i].cpu);
		if (!ptr || (ptr&4095) || !page(pages[i].physical)) return false;
		for (size_t j=0;j<i;++j)
			if (pages[i].cpu==pages[j].cpu || pages[i].physical==pages[j].physical) return false;
	}
	for (size_t i=0;i<m;++i) {
		const auto& x=maps[i];
		const auto rights=uint8_t(x.access);
		if (!x.iova || x.iova>=kVaLimit || (x.iova&4095) || !page(x.physical)
			|| (rights!=1 && rights!=3) || (i && maps[i-1].iova>=x.iova)) return false;
		for (size_t j=0;j<n;++j)
			if (pages[j].physical==x.physical) return false;
		// In this small boot owner each backing page has exactly one device
		// alias, so a read-only mapping cannot be bypassed by another leaf.
		for (size_t j=0;j<i;++j)
			if (maps[j].physical==x.physical) return false;
	}
	size_t need=1;
	for (size_t i=0;i<m;++i) {
		if (!i || (maps[i-1].iova>>30)!=(maps[i].iova>>30)) ++need;
		if (!i || (maps[i-1].iova>>21)!=(maps[i].iova>>21)) ++need;
	}
	if (need>n) return false;
	for (size_t i=0;i<need;++i) fillPage(pages[i].cpu,0);
	size_t next=1,l2=0,l1=0;
	for (size_t i=0;i<m;++i) {
		const auto& x=maps[i];
		if (!i || (maps[i-1].iova>>30)!=(x.iova>>30)) {
			l2=next++;
			pages[0].cpu[(x.iova>>30)&511]=pages[l2].physical|3;
		}
		if (!i || (maps[i-1].iova>>21)!=(x.iova>>21)) {
			l1=next++;
			pages[l2].cpu[(x.iova>>21)&511]=pages[l1].physical|3;
		}
		pages[l1].cpu[(x.iova>>12)&511]=x.physical|uint8_t(x.access);
	}
	out={pages[0].physical,need};
	return true;
}
}
#endif
