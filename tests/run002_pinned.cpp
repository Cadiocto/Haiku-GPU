// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/PinnedCopyMemory.h"
#include <assert.h>
#include <stdio.h>
#include <initializer_list>
#include <string.h>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[kGpuPage * kPageCount];
static bool areaLive, held, failDelete;
static int pageFailure = -1;
static unsigned dropCount, mapped;
static bool duplicateHost, outsideHost, misalignedHost;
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
	if (entry->address == 0x300000 + (kPageCount - 1)*kGpuPage) {
		if (duplicateHost) entry->address = 0x300000;
		if (outsideHost) entry->address = UINT64_C(1) << 39;
		if (misalignedHost) ++entry->address;
	}
	entry->size = n;
	return B_OK;
}
static bool hold(void*) { assert(!held); return held = true; }
static bool mapPage(void*, uint64_t physical, uint64_t& dma)
{
	assert(held && areaLive);
	++mapped;
	dma = physical + 0x400000;
	return pageFailure != int((physical - 0x300000) / kGpuPage);
}
static bool drop(void*) { assert(held); ++dropCount; held = false; return true; }

int main()
{
	const DmaOwner owner{nullptr, hold, mapPage, drop};
	const DmaRange forbidden{0x780000, 4096};
	const DmaRange hostReserved{0x100000,4096};
	const CopyMemoryPolicy policy{{&hostReserved,1,UINT64_C(1)<<39},{&forbidden,1,kVaLimit}};
	PinnedCopyMemory mem;
	assert(allocatePinnedCopy(mem, owner, 3, {}) == B_BAD_VALUE);
	assert(allocatePinnedCopy(mem, owner, 3, policy) == B_OK);
	assert(mem.root == 0x700000 && mem.mapped == kPageCount);
	assert(allocatePinnedCopy(mem, owner, 3, policy) == B_BUSY);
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
		assert(allocatePinnedCopy(mem, owner, 3, policy) == B_BAD_DATA);
		assert(!areaLive && !held && mem.area < 0 && mem.root == 0);
	}
	pageFailure = 2;
	failDelete = true;
	assert(allocatePinnedCopy(mem, owner, 3, policy) == B_BUSY);
	assert(areaLive && !held && mem.area == 19);
	failDelete = false;
	assert(releaseUnpublishedCopy(mem) == B_OK && !areaLive);
	assert(dropCount == 14);
	pageFailure = -1;
	const DmaRange lastHost{0x300000 + (kPageCount-1)*kGpuPage,4096};
	const DmaRange lastDma{0x700000 + (kPageCount-1)*kGpuPage,4096};
	auto blocked = policy;
	blocked.host.ranges = &lastHost;
	mapped = 0;
	assert(allocatePinnedCopy(mem,owner,3,blocked) == B_BAD_DATA && !mapped);
	for (bool* fault : {&duplicateHost,&outsideHost,&misalignedHost}) {
		*fault = true;
		assert(allocatePinnedCopy(mem,owner,3,policy) == B_BAD_DATA && !mapped);
		*fault = false;
	}
	memset(bytes,0x26,sizeof(bytes));
	blocked = policy;
	blocked.device.ranges = &lastDma;
	assert(allocatePinnedCopy(mem,owner,3,blocked) == B_BAD_DATA && mapped == kPageCount);
	for (auto b : bytes) assert(b == 0x26); // no page-table stores before full admission
	assert(!areaLive && !held);

	// Production source/destination staging and whole-buffer verifier for
	// bounded XRGB8888 rectangles; this path never submits hardware work.
	{
		assert(allocatePinnedCopy(mem,owner,3,policy)==B_OK);
		alignas(32) uint8_t src[kBacking],dst[kBacking],before[kBacking],expected[kBacking];
		for(size_t i=0;i<kBacking;++i) {
			src[i]=uint8_t(i*7u+1u); dst[i]=uint8_t(i*13u+9u);
		}
		memcpy(before,src,kBacking); memcpy(expected,dst,kBacking);
		const BltRequest request{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
			5,2,32,64,32,96,uint32_t(kBacking),uint32_t(kBacking),0,0};
		for(uint32_t y=0;y<request.height;++y)
			memcpy(expected+request.destinationOffset+y*request.destinationPitch,
				src+request.sourceOffset+y*request.sourcePitch,request.width*4);
		assert(stagePinnedBlt(mem,0x9100abcd,request,src,dst));
		assert(memcmp(mem.bltSourceExpected,src,kBacking)==0);
		assert(memcmp(mem.bltDestinationExpected,expected,kBacking)==0);
		const Completion complete{7,7,0x9100abcd,~uint32_t(0x9100abcd),true,true};
		assert(checkPinnedBlt(mem,complete).result==Result::WrongDestination);
		auto* privateSource=bytes+kSourcePage*kGpuPage;
		auto* privateDestination=bytes+kDestinationPage*kGpuPage;
		for(uint32_t y=0;y<request.height;++y)
			memcpy(privateDestination+request.destinationOffset+y*request.destinationPitch,
				privateSource+request.sourceOffset+y*request.sourcePitch,request.width*4);
		assert(checkPinnedBlt(mem,complete).result==Result::Passed);
		assert(checkPinnedBlt(mem,complete).fillResult==Result::Passed);
		assert(memcmp(src,before,kBacking)==0);
		privateSource[0]^=1;
		assert(checkPinnedBlt(mem,complete).result==Result::SourceChanged);
		privateSource[0]^=1;
		privateDestination[0]^=1;
		assert(checkPinnedBlt(mem,complete).result==Result::GuardChanged);
		assert(releaseUnpublishedCopy(mem)==B_OK);
	}

	puts("PASS: physical exclusions, duplicate and width checks before DMA and IOVA checks before PTE stores");
	puts("PASS: mock kernel pinned allocator, partial failure and cleanup retry");
}
