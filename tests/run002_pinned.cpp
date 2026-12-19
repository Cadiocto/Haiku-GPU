// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/PinnedCopyMemory.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[kGpuPage * kPageCount];
static bool areaLive, held, failDelete;
static int pageFailure = -1;
static unsigned dropCount;
area_id create_area(const char*, void** p, unsigned spec, size_t n,
	unsigned lock, unsigned protection)
{
	assert(held && !areaLive && n == sizeof(bytes) && spec == B_ANY_KERNEL_ADDRESS
		&& lock == B_FULL_LOCK && protection == (B_KERNEL_READ_AREA | B_KERNEL_WRITE_AREA));
	*p = bytes;
	areaLive = true;
	return 19;
}
status_t delete_area(area_id a)
{
	assert(!held && areaLive && a == 19);
	if (failDelete) return B_BUSY;
	areaLive = false;
	return B_OK;
}
int32_t get_memory_map(const void* p, size_t n, physical_entry* entry, int32_t count)
{
	assert(held && areaLive && n == kGpuPage && count == 1);
	entry->address = 0x300000 + (static_cast<const uint8_t*>(p) - bytes);
	entry->size = n;
	return B_OK;
}
static bool hold(void*) { assert(!held); return held = true; }
static bool mapPage(void*, uint64_t physical, uint64_t& dma)
{
	assert(held && areaLive);
	dma = physical + 0x400000;
	return pageFailure != int((physical - 0x300000) / kGpuPage);
}
static bool drop(void*) { assert(held); ++dropCount; held = false; return true; }

int main()
{
	const DmaOwner owner{nullptr, hold, mapPage, drop};
	const DmaRange forbidden{0x780000, 4096};
	PinnedCopyMemory mem;
	assert(allocatePinnedCopy(mem, owner, 3, nullptr, 0) == B_BAD_VALUE);
	assert(allocatePinnedCopy(mem, owner, 3, &forbidden, 1) == B_OK);
	assert(mem.root == 0x700000 && mem.mapped == kPageCount);
	assert(allocatePinnedCopy(mem, owner, 3, &forbidden, 1) == B_BUSY);
	const uint32_t nonce = 0x86afa0;
	assert(stagePinnedCopy(mem, nonce, {true, 0xd81234ab}));
	assert(!stagePinnedCopy(mem, nonce + 1));
	const auto* src = bytes + kSourcePage * kGpuPage + kGuard;
	auto* dst = bytes + kDestinationPage * kGpuPage + kGuard;
	assert(src[0] == 0xab && src[1] == 0x34 && src[2] == 0x12 && src[3] == 0xd8);
	const Completion done{4, 4, nonce, ~nonce, true, true};
	assert(checkPinnedCopy(mem, done).mismatches == kPayload);
	// Simulation of readback only, not a production fallback.
	memcpy(dst, src, kPayload);
	assert(checkPinnedCopy(mem, done).result == Result::Passed);
	assert(releaseUnpublishedCopy(mem) == B_OK && mem.area < 0 && !areaLive);
	for (int i = 0; i < int(kPageCount); i++) {
		pageFailure = i;
		assert(allocatePinnedCopy(mem, owner, 3, &forbidden, 1) == B_BAD_DATA);
		assert(!areaLive && !held && mem.area < 0 && mem.root == 0);
	}
	pageFailure = 2;
	failDelete = true;
	assert(allocatePinnedCopy(mem, owner, 3, &forbidden, 1) == B_BUSY);
	assert(areaLive && !held && mem.area == 19);
	failDelete = false;
	assert(releaseUnpublishedCopy(mem) == B_OK && !areaLive);
	assert(dropCount == 14);
	puts("PASS: mock kernel pinned allocator, partial failure and cleanup retry");
}
