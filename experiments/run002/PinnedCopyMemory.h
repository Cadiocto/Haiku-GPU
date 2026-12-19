// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_PINNED_COPY_MEMORY_H
#define RENKU_N150_PINNED_COPY_MEMORY_H
#include "PrivatePpgtt.h"

namespace n150_copy {
// A separate, non-publishing RenkuOS kernel component. The DMA owner must
// establish physical-to-device translation and retention; a PCI BAR, a CPU
// physical address, or a software guess cannot authorize DMA.
struct DmaOwner {
	void* cookie;
	bool (*hold)(void*);
	bool (*mapPinnedPage)(void*, uint64_t physical, uint64_t& deviceAddress);
	void (*drop)(void*);
};
struct PinnedCopyMemory {
	PinnedCopyMemory() = default;
	PinnedCopyMemory(const PinnedCopyMemory&) = delete;
	PinnedCopyMemory& operator=(const PinnedCopyMemory&) = delete;
	int32_t area = -1;
	void* cpu = nullptr;
	DmaOwner owner{};
	unsigned mapped = 0;
	uint64_t root = 0;
	uint32_t stagedNonce = 0;
	Pattern stagedPattern{};
};
// Calls must be serialized. On a partial cleanup error the area remains
// recorded in memory so the owner can retry; do not destroy that record.
int32_t allocatePinnedCopy(PinnedCopyMemory& memory, DmaOwner owner,
	unsigned pat, const DmaRange* excluded, size_t count);
// Stage a fixed copy or replicated-pixel BLT. CPU writes only the source and
// poisons the destination; the same BCS packet performs either operation.
// These functions require CPU ownership/visibility; they cannot establish it.
bool stagePinnedCopy(PinnedCopyMemory& memory, uint32_t nonce,
	Pattern pattern = {});
Check checkPinnedCopy(const PinnedCopyMemory& memory, const Completion& c);
// ONLY valid prior to hardware publication. No caller can publish these
// pages through this component. Future scheduler needs explicit lifetime API.
int32_t releaseUnpublishedCopy(PinnedCopyMemory& memory);
} // namespace n150_copy
#endif
