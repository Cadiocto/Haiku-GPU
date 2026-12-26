// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <string.h>
#include "MapPinnedPages.h"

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
	for (auto& page : memory.privatePages) page = {};
	memory.stagedNonce = 0;
	memory.stagedPattern = {};
	memory.stagedBlt = {};
	memory.hasBlt = false;
	memset(memory.bltSourceExpected,0,sizeof(memory.bltSourceExpected));
	memset(memory.bltDestinationExpected,0,sizeof(memory.bltDestinationExpected));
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
	unsigned pat, const CopyMemoryPolicy& policy, bool includeGlobal, JobObserver observer)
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
		observer.fail(JobRefusal::Allocate,"pin_area",area);
		releaseUnpublishedCopy(memory);
		return area;
	}
	memory.area = area;
	memory.cpu = cpu;
	auto& pages = memory.privatePages;
	uint64_t addresses[kPageCount + kGlobalPages]{};
	const auto fail = [&](const char* where) -> int32_t {
		observer.fail(JobRefusal::Allocate,where,B_BAD_DATA);
		const auto result = releaseUnpublishedCopy(memory);
		return result != B_OK ? result : B_BAD_DATA;
	};
	if (!mapPinnedPages(cpu,total,owner,policy,addresses,[](unsigned index){
		// In the guarded BCS copy+color job both pages of the input
		// surface are read-only to a translated requester.
		return index<kSourcePage || index>=kSourcePage+kBacking/kGpuPage;
	})) return fail("map_pinned");
	for (unsigned i = 0; i < total; ++i) {
		void* p = static_cast<uint8_t*>(cpu) + i * kGpuPage;
		auto& page = i < kPageCount ? pages[i] : memory.global[i-kPageCount];
		page = {reinterpret_cast<uint64_t*>(p),addresses[i]};
		if (i >= kPageCount) fillPage(page.cpu,0);
		++memory.mapped;
	}
	if (!buildPrivatePpgtt(pages,pat,policy.device.ranges,policy.device.count)) return fail("private_ppgtt");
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

bool stagePinnedBlt(PinnedCopyMemory& memory,uint32_t nonce,const BltRequest& request,
	const void* source,const void* destination)
{
	if (!memory.cpu || !memory.root || memory.mapped<kPageCount || !nonce
		|| memory.stagedNonce || !validBltRequest(request) || !destination
		|| (request.operation==uint32_t(BltOperation::Fill) && source))
		return false;
	const bool copy=request.operation==uint32_t(BltOperation::Copy);
	const uintptr_t dst=reinterpret_cast<uintptr_t>(destination);
	if (!dst || dst>UINTPTR_MAX-kBacking) return false;
	uintptr_t src=0;
	if (copy) {
		src=reinterpret_cast<uintptr_t>(source);
		if (!src || src>UINTPTR_MAX-kBacking
			|| (src<dst ? dst-src<kBacking : src-dst<kBacking))
			return false;
	}
	const uintptr_t privateStart=reinterpret_cast<uintptr_t>(memory.cpu);
	const uintptr_t privateBytes=uintptr_t(memory.mapped)*kGpuPage;
	const uintptr_t privateEnd=privateStart+privateBytes;
	if (privateEnd<privateStart || (dst<privateEnd && privateStart<dst+kBacking)
		|| (copy && src<privateEnd && privateStart<src+kBacking))
		return false;

	auto* bytes=static_cast<uint8_t*>(memory.cpu);
	auto* stagedSource=bytes+kSourcePage*kGpuPage;
	auto* stagedDestination=bytes+kDestinationPage*kGpuPage;
	memset(stagedSource,0,kBacking);
	if (copy) memcpy(stagedSource,source,kBacking);
	memcpy(stagedDestination,destination,kBacking);
	memcpy(memory.bltSourceExpected,stagedSource,kBacking);
	memcpy(memory.bltDestinationExpected,stagedDestination,kBacking);
	if (copy) {
		for (uint32_t y=0;y<request.height;++y)
			memcpy(memory.bltDestinationExpected+request.destinationOffset+y*request.destinationPitch,
				memory.bltSourceExpected+request.sourceOffset+y*request.sourcePitch,
				size_t(request.width)*4);
	} else {
		for (uint32_t y=0;y<request.height;++y)
			for (uint32_t x=0;x<request.width;++x)
				memcpy(memory.bltDestinationExpected+request.destinationOffset+y*request.destinationPitch+x*4,
					&request.color,sizeof(request.color));
	}
	memory.stagedBlt=request;
	memory.hasBlt=true;
	memory.stagedPattern={};
	memory.stagedNonce=nonce;
	return true;
}

Check checkPinnedBlt(const PinnedCopyMemory& memory,const Completion& c)
{
	if (!memory.cpu || !memory.root || memory.mapped<kPageCount
		|| !memory.stagedNonce || !memory.hasBlt || !validBltRequest(memory.stagedBlt))
		return {Result::BadInput,0,kBacking};
	if (!c.retired || !c.expectedSequence || c.sequence!=c.expectedSequence
		|| c.nonce!=memory.stagedNonce || c.complement!=~memory.stagedNonce)
		return {Result::NoCompletion,0,kBacking};
	if (!c.cpuVisible) return {Result::NotVisible,0,kBacking};
	const auto* bytes=static_cast<const uint8_t*>(memory.cpu);
	const auto* source=bytes+kSourcePage*kGpuPage;
	const auto* destination=bytes+kDestinationPage*kGpuPage;
	for (size_t i=0;i<kBacking;++i)
		if (source[i]!=memory.bltSourceExpected[i])
			return {Result::SourceChanged,0,i};
	size_t mismatch=0,first=kBacking;
	const auto& request=memory.stagedBlt;
	for (size_t i=0;i<kBacking;++i) {
		if (destination[i]==memory.bltDestinationExpected[i]) continue;
		bool inside=false;
		for (uint32_t y=0;y<request.height;++y) {
			const size_t begin=request.destinationOffset+size_t(y)*request.destinationPitch;
			const size_t end=begin+size_t(request.width)*4;
			if (i>=begin && i<end) { inside=true; break; }
		}
		if (!inside) return {Result::GuardChanged,0,i};
		if (mismatch++==0) first=i;
	}
	return {mismatch ? Result::WrongDestination : Result::Passed,mismatch,first,Result::Passed};
}
} // namespace n150_copy
