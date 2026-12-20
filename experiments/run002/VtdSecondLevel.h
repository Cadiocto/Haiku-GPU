// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_SECOND_LEVEL_H
#define RENKU_RUN002_VTD_SECOND_LEVEL_H
#include "PrivatePpgtt.h"
#include "VtdWalk.h"

namespace n150_copy {
enum class VtdAccess : uint8_t { Read=1, ReadWrite=3 };
struct VtdSlMap {
	uint64_t iova;
	uint64_t physical;
	VtdAccess access;
	// Explicit contiguous 4 KiB leaves with identical permissions.
	// Existing three-field initializers still describe exactly one page.
	uint32_t pageCount=1;
};
struct VtdSlPage {
	uint64_t* cpu;
	uint64_t physical; // a VT-d page-table pointer is a host PA, NOT a GPU IOVA
};
struct VtdSlImage {
	uint64_t rootPhysical=0;
	size_t used=0;
	VtdAw aw=VtdAw::Invalid;
};
constexpr size_t kVtdSlMaxTables=128;
constexpr size_t kVtdSlMaxMaps=4096;

// Count the exact number of populated table pages, not the size of the
// envelope spanning holes. Return 0 for an invalid or oversized request.
// IOVA streams are strictly ordered. Host backing can be in any order.
inline size_t vtdSlTableCount(const VtdSlMap* maps,size_t m,unsigned hostBits,
	VtdAw aw=VtdAw::Three)
{
	if (!maps || !m || m>kVtdSlMaxMaps || hostBits<39 || hostBits>52) return 0;
	const uint64_t hostLimit=UINT64_C(1)<<hostBits;
	static_assert(kVaLimit==(UINT64_C(1)<<39), "one PDP table covers the complete IOVA window");
	if (aw!=VtdAw::Three && aw!=VtdAw::Four) return 0;
	size_t need=aw==VtdAw::Four ? 2 : 1; // optional PML4, then a single PDP
	uint64_t last=0;
	for (size_t i=0;i<m;++i) {
		const auto& x=maps[i];
		const uint64_t bytes=uint64_t(x.pageCount)*kGpuPage;
		if (!bytes || x.iova<=last || (x.iova&4095) || x.iova>=kVaLimit
			|| bytes>kVaLimit-x.iova || !x.physical || (x.physical&4095)
			|| x.physical>=hostLimit || bytes>hostLimit-x.physical
			|| (x.access!=VtdAccess::Read && x.access!=VtdAccess::ReadWrite))
			return 0;
		const uint64_t end=x.iova+bytes-1;
		// Each occupied 1 GiB group needs one PD, each 2 MiB group one PT.
		need+=(end>>30)-(x.iova>>30)+(!i || (last>>30)!=(x.iova>>30));
		need+=(end>>21)-(x.iova>>21)+(!i || (last>>21)!=(x.iova>>21));
		if (need>kVtdSlMaxTables) return 0;
		last=end;
	}
	return need;
}

// Both the run and the table PA have already passed alignment/width checks.
inline bool vtdSlContainsPage(const VtdSlMap& x,uint64_t pa)
{
	return pa>=x.physical && pa-x.physical<uint64_t(x.pageCount)*kGpuPage;
}

// Legacy 3/4-level image, IOVA < 2^39, 4 KiB pages only. Caller owns
// scrubbed, pinned RAM; no MMIO, root/context installation or IOTLB invalidation.
// It is illegal to use this builder on pages ever visible to a walking device.
// No automatic identity ranges. The owner must explicitly inventory/map all
// preserved firmware and display ranges before installing an image.
inline bool buildVtdSecondLevel(const VtdSlPage* pages,size_t n,
	const VtdSlMap* maps,size_t m,unsigned hostBits,VtdSlImage& out,
	VtdAw aw=VtdAw::Three)
{
	if (!pages || n<3 || n>kVtdSlMaxTables || out.rootPhysical || out.used) return false;
	const size_t need=vtdSlTableCount(maps,m,hostBits,aw);
	if (!need || need>n) return false;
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
		for (size_t j=0;j<n;++j)
			if (vtdSlContainsPage(x,pages[j].physical)) return false;
		// Check intervals, not a quadratic expansion of per-page aliases.
		for (size_t j=0;j<i;++j)
			if (vtdSlContainsPage(maps[j],x.physical)
				|| vtdSlContainsPage(x,maps[j].physical)) return false;
	}
	for (size_t i=0;i<need;++i) fillPage(pages[i].cpu,0);
	// Only PML4[0] may be populated, even on a 48-bit-capable unit.
	const size_t pdp=aw==VtdAw::Four ? 1 : 0;
	if (pdp) pages[0].cpu[0]=pages[pdp].physical|3;
	size_t next=pdp+1,l2=0,l1=0;
	uint64_t previous=0;
	for (size_t i=0;i<m;++i) {
		const auto& x=maps[i];
		for (uint32_t j=0;j<x.pageCount;++j) {
			const auto offset=uint64_t(j)*kGpuPage;
			const auto va=x.iova+offset;
			if (!previous || (previous>>30)!=(va>>30)) {
				l2=next++;
				pages[pdp].cpu[(va>>30)&511]=pages[l2].physical|3;
			}
			if (!previous || (previous>>21)!=(va>>21)) {
				l1=next++;
				pages[l2].cpu[(va>>21)&511]=pages[l1].physical|3;
			}
			pages[l1].cpu[(va>>12)&511]=(x.physical+offset)|uint8_t(x.access);
			previous=va;
		}
	}
	out={pages[0].physical,need,aw};
	return true;
}
// A detached legacy root/context pair for a *dedicated* remapping unit.
// Neither table can be used to replace a shared or scalable-mode root.
inline bool buildVtdDedicatedRoot(VtdSlPage root,VtdSlPage context,VtdSlImage sl,
	unsigned hostBits,uint16_t domain)
{
	if (hostBits<39 || hostBits>52 || domain<2
		|| (sl.aw!=VtdAw::Three && sl.aw!=VtdAw::Four)
		|| sl.used<(sl.aw==VtdAw::Four ? 4u : 3u) || sl.used>kVtdSlMaxTables) return false;
	const uint64_t limit=UINT64_C(1)<<hostBits;
	const auto page=[&](uint64_t pa) { return pa && pa<limit && !(pa&4095); };
	const uintptr_t rootCpu=reinterpret_cast<uintptr_t>(root.cpu);
	const uintptr_t contextCpu=reinterpret_cast<uintptr_t>(context.cpu);
	if (!rootCpu || !contextCpu || ((rootCpu|contextCpu)&4095) || rootCpu==contextCpu
		|| !page(root.physical) || !page(context.physical) || !page(sl.rootPhysical)
		|| root.physical==context.physical || root.physical==sl.rootPhysical
		|| context.physical==sl.rootPhysical) return false;
	fillPage(root.cpu,0);
	fillPage(context.cpu,0);
	constexpr unsigned igdDevFn=2u<<3;
	context.cpu[2*igdDevFn+1]=(uint64_t(domain)<<8)|uint8_t(sl.aw);
	context.cpu[2*igdDevFn]=sl.rootPhysical|1; // present, TT=0 second level, faults enabled
	root.cpu[0]=context.physical|1; // bus 0 only
	return true;
}
}
#endif
