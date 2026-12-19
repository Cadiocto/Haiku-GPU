// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_MAP_PINNED_PAGES_H
#define RENKU_RUN002_MAP_PINNED_PAGES_H
#include <KernelExport.h>
#include "PinnedCopyMemory.h"
namespace n150_copy {
// Caller holds the DMA lease and already owns a native B_FULL_LOCK area.
// Do not fill the output on failure. Caller must revoke partial DMA maps.
template<unsigned Capacity>
bool mapPinnedPages(void* cpu,unsigned total,DmaOwner owner,
	const CopyMemoryPolicy& policy,uint64_t (&addresses)[Capacity],
	bool (*writable)(unsigned)=nullptr)
{
	static_assert(Capacity <= 160);
	if (!total || total > Capacity || !owner.mapPinnedPage
		|| !validCopyMemoryPolicy(policy)) return false;
	uint64_t physical[Capacity]{}, device[Capacity]{};
	const auto allowed = [](uint64_t addr, AddressRestrictions r) {
		if (!addr || (addr & (kGpuPage - 1)) || addr > r.limit - kGpuPage)
			return false;
		for (size_t j = 0; j < r.count; ++j)
			if (intersectsDmaPage(addr,r.ranges[j])) return false;
		return true;
	};
	const uintptr_t start = reinterpret_cast<uintptr_t>(cpu);
	if (!start || (start & (kGpuPage - 1)) || start > UINTPTR_MAX - (total * kGpuPage - 1))
		return false;
	// First validate every pinned physical page. A late host-page rejection
	// must not have invoked the remapper for ANY page of the allocation.
	for (unsigned i = 0; i < total; ++i) {
		const void* p = static_cast<const uint8_t*>(cpu) + i * kGpuPage;
		physical_entry entry{};
		// Native get_memory_map returns status, not the number of entries.
		if (get_memory_map(p,kGpuPage,&entry,1) != B_OK
			|| entry.size != kGpuPage || !allowed(entry.address,policy.host))
			return false;
		for (unsigned j = 0; j < i; ++j)
			if (entry.address == physical[j]) return false;
		physical[i] = entry.address;
	}
	for (unsigned i = 0; i < total; ++i) {
		const bool mapped=owner.mapPinnedPageAccess
			? owner.mapPinnedPageAccess(owner.cookie,physical[i],device[i],!writable || writable(i))
			: owner.mapPinnedPage(owner.cookie,physical[i],device[i]);
		if (!mapped || !allowed(device[i],policy.device)) return false;
		for (unsigned j = 0; j < i; ++j)
			if (device[i] == device[j]) return false;
	}
	if (owner.seal && !owner.seal(owner.cookie)) return false;
	for (unsigned i = 0; i < total; ++i) addresses[i] = device[i];
	return true;
}
}
#endif
