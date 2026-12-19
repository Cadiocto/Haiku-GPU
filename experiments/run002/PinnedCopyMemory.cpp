// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "PinnedCopyMemory.h"

namespace n150_copy {
static int32_t freeCopy(PinnedCopyMemory& memory)
{
	// Drop mappings and owner before unpinning the virtual area. The hook
	// contract requires drop() to synchronously revoke all mappings.
	if (memory.owner.drop) {
		if (!memory.owner.drop(memory.owner.cookie))
			return B_BUSY;
		memory.owner = {};
	}
	memory.mapped = 0;
	memory.root = 0;
	for (auto& page : memory.global) page = {};
	memory.stagedNonce = 0;
	memory.stagedPattern = {};
	if (memory.area >= 0) {
		const status_t result = delete_area(memory.area);
		if (result != B_OK)
			return result;
	}
	memory.area = -1;
	memory.cpu = nullptr;
	return B_OK;
}

int32_t releaseUnpublishedCopy(PinnedCopyMemory& memory)
{
	return memory.fMayBePublished ? B_BUSY : freeCopy(memory);
}

int32_t releaseRetiredCopy(PinnedCopyMemory& memory)
{
	if (!memory.fMayBePublished || !memory.fRetired) return B_BUSY;
	const auto result = freeCopy(memory);
	if (result == B_OK) memory.fMayBePublished = memory.fRetired = false;
	return result;
}

int32_t allocatePinnedCopy(PinnedCopyMemory& memory, DmaOwner owner,
	unsigned pat, const CopyMemoryPolicy& policy, bool includeGlobal)
{
	static_assert(B_PAGE_SIZE == kGpuPage);
	if (memory.area >= 0 || memory.cpu || memory.owner.drop)
		return B_BUSY;
	if (!owner.hold || !owner.mapPinnedPage || !owner.drop
		|| !validCopyMemoryPolicy(policy) || pat > 3)
		return B_BAD_VALUE;
	if (!owner.hold(owner.cookie))
		return B_NOT_SUPPORTED;
	memory.owner = owner;
	void* cpu = nullptr;
	const unsigned total = kPageCount + (includeGlobal ? kGlobalPages : 0);
	const area_id area = create_area("N150 private offscreen copy", &cpu,
		B_ANY_KERNEL_ADDRESS, total * kGpuPage, B_FULL_LOCK,
		B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA);
	if (area < B_OK) {
		releaseUnpublishedCopy(memory);
		return area;
	}
	memory.area = area;
	memory.cpu = cpu;
	DmaPage pages[kPageCount]{};
	uint64_t physical[kPageCount + kGlobalPages]{}, addresses[kPageCount + kGlobalPages]{};
	const auto fail = [&]() -> int32_t {
		const auto result = releaseUnpublishedCopy(memory);
		return result != B_OK ? result : B_BAD_DATA;
	};
	const auto allowed = [](uint64_t addr, AddressRestrictions r) {
		if (!addr || (addr & (kGpuPage - 1)) || addr > r.limit - kGpuPage)
			return false;
		for (size_t j = 0; j < r.count; ++j)
			if (intersectsDmaPage(addr,r.ranges[j])) return false;
		return true;
	};
	const uintptr_t start = reinterpret_cast<uintptr_t>(cpu);
	if (!start || (start & (kGpuPage - 1)) || start > UINTPTR_MAX - (total * kGpuPage - 1))
		return fail();
	// First validate every pinned physical page. A late host-page rejection
	// must not have invoked the remapper for ANY page of the allocation.
	for (unsigned i = 0; i < total; ++i) {
		const void* p = static_cast<const uint8_t*>(cpu) + i * kGpuPage;
		physical_entry entry{};
		// Native get_memory_map returns status, not the number of entries.
		if (get_memory_map(p,kGpuPage,&entry,1) != B_OK
			|| entry.size != kGpuPage || !allowed(entry.address,policy.host))
			return fail();
		for (unsigned j = 0; j < i; ++j)
			if (entry.address == physical[j]) return fail();
		physical[i] = entry.address;
	}
	for (unsigned i = 0; i < total; ++i) {
		if (!owner.mapPinnedPage(owner.cookie,physical[i],addresses[i])
			|| !allowed(addresses[i],policy.device)) return fail();
		for (unsigned j = 0; j < i; ++j)
			if (addresses[i] == addresses[j]) return fail();
	}
	for (unsigned i = 0; i < total; ++i) {
		void* p = static_cast<uint8_t*>(cpu) + i * kGpuPage;
		auto& page = i < kPageCount ? pages[i] : memory.global[i-kPageCount];
		page = {reinterpret_cast<uint64_t*>(p),addresses[i]};
		if (i >= kPageCount) fillPage(page.cpu,0);
		++memory.mapped;
	}
	if (!buildPrivatePpgtt(pages,pat,policy.device.ranges,policy.device.count)) return fail();
	memory.root = pages[0].dma;
	return B_OK;
}
bool stagePinnedCopy(PinnedCopyMemory& memory, uint32_t nonce, Pattern pattern)
{
	if (!memory.cpu || !memory.root || memory.mapped < kPageCount
		|| memory.stagedNonce)
		return false;
	auto* bytes = static_cast<uint8_t*>(memory.cpu);
	if (!prepare(bytes + kSourcePage * kGpuPage,
		bytes + kDestinationPage * kGpuPage, kStorage, nonce, pattern))
		return false;
	memory.stagedNonce = nonce;
	memory.stagedPattern = pattern;
	return true;
}

Check checkPinnedCopy(const PinnedCopyMemory& memory, const Completion& c)
{
	if (!memory.cpu || !memory.root || memory.mapped < kPageCount || !memory.stagedNonce)
		return {Result::BadInput, 0, kStorage};
	const auto* bytes = static_cast<const uint8_t*>(memory.cpu);
	return inspect(bytes + kSourcePage * kGpuPage,
		bytes + kDestinationPage * kGpuPage, kStorage,
		memory.stagedNonce, c, memory.stagedPattern);
}
} // namespace n150_copy
