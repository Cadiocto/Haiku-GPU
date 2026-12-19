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
	unsigned pat, const DmaRange* excluded, size_t count, bool includeGlobal)
{
	static_assert(B_PAGE_SIZE == kGpuPage);
	if (memory.area >= 0 || memory.cpu || memory.owner.drop)
		return B_BUSY;
	if (!owner.hold || !owner.mapPinnedPage || !owner.drop || !count
		|| !excluded || count > 64 || pat > 3)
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
	uint64_t addresses[kPageCount + kGlobalPages]{};
	const auto fail = [&]() -> int32_t {
		const auto result = releaseUnpublishedCopy(memory);
		return result != B_OK ? result : B_BAD_DATA;
	};
	for (size_t j = 0; j < count; ++j)
		if (!excluded[j].bytes || excluded[j].start >= kVaLimit
			|| excluded[j].bytes > kVaLimit - excluded[j].start) return fail();
	for (unsigned i = 0; i < total; i++) {
		void* p = static_cast<uint8_t*>(cpu) + i * kGpuPage;
		physical_entry entry{};
		// Native get_memory_map returns status, not the number of entries.
		if (get_memory_map(p, kGpuPage, &entry, 1) != B_OK
			|| entry.size != kGpuPage
			|| !owner.mapPinnedPage(owner.cookie, entry.address, addresses[i])
			|| !validDmaPage(addresses[i]))
			return fail();
		for (unsigned j = 0; j < i; ++j)
			if (addresses[i] == addresses[j]) return fail();
		for (size_t j = 0; j < count; ++j)
			if (intersectsDmaPage(addresses[i], excluded[j])) return fail();
		auto& page = i < kPageCount ? pages[i] : memory.global[i-kPageCount];
		page = {reinterpret_cast<uint64_t*>(p), addresses[i]};
		if (i >= kPageCount) fillPage(page.cpu, 0);
		++memory.mapped;
	}
	if (!buildPrivatePpgtt(pages, pat, excluded, count)) return fail();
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
