// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "PinnedCopyMemory.h"

namespace n150_copy {
int32_t releaseUnpublishedCopy(PinnedCopyMemory& memory)
{
	// Drop mappings and owner before unpinning the virtual area. The hook
	// contract requires drop() to synchronously revoke all mappings.
	if (memory.owner.drop) {
		memory.owner.drop(memory.owner.cookie);
		memory.owner = {};
	}
	memory.mapped = 0;
	memory.root = 0;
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

int32_t allocatePinnedCopy(PinnedCopyMemory& memory, DmaOwner owner,
	unsigned pat, const DmaRange* excluded, size_t count)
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
	const area_id area = create_area("N150 private offscreen copy", &cpu,
		B_ANY_KERNEL_ADDRESS, kPageCount * kGpuPage, B_FULL_LOCK,
		B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA);
	if (area < B_OK) {
		releaseUnpublishedCopy(memory);
		return area;
	}
	memory.area = area;
	memory.cpu = cpu;
	DmaPage pages[kPageCount]{};
	for (unsigned i = 0; i < kPageCount; i++) {
		void* p = static_cast<uint8_t*>(cpu) + i * kGpuPage;
		physical_entry entry{};
		// Native get_memory_map returns status, not the number of entries.
		if (get_memory_map(p, kGpuPage, &entry, 1) != B_OK
			|| entry.size != kGpuPage
			|| !owner.mapPinnedPage(owner.cookie, entry.address, pages[i].dma)) {
			const auto result = releaseUnpublishedCopy(memory);
			return result != B_OK ? result : B_BAD_DATA;
		}
		pages[i].cpu = static_cast<uint64_t*>(p);
		++memory.mapped;
	}
	if (!buildPrivatePpgtt(pages, pat, excluded, count)) {
		const auto result = releaseUnpublishedCopy(memory);
		return result != B_OK ? result : B_BAD_DATA;
	}
	memory.root = pages[0].dma;
	return B_OK;
}
bool stagePinnedCopy(PinnedCopyMemory& memory, uint32_t nonce, Pattern pattern)
{
	if (!memory.cpu || !memory.root || memory.mapped != kPageCount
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
	if (!memory.cpu || !memory.root || memory.mapped != kPageCount || !memory.stagedNonce)
		return {Result::BadInput, 0, kStorage};
	const auto* bytes = static_cast<const uint8_t*>(memory.cpu);
	return inspect(bytes + kSourcePage * kGpuPage,
		bytes + kDestinationPage * kGpuPage, kStorage,
		memory.stagedNonce, c, memory.stagedPattern);
}
} // namespace n150_copy
