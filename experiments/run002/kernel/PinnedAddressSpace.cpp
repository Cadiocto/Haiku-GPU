// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <stdlib.h>
#include <string.h>
#include "MapPinnedPages.h"
#include "NativeCache.h"
#include "PinnedAddressSpace.h"

namespace n150_copy {
int32_t PinnedAddressSpace::create(DmaOwner owner,const CopyMemoryPolicy& policy,
	const NativeVmPage* requested,unsigned data,unsigned tables,unsigned pat)
{
	if (fArea>=0 || fOwner.drop) return B_BUSY;
	if (!requested || !data || data>kPpgttMaxBindings || tables<8 || tables>kPpgttMaxTables
		|| pat>3 || !owner.hold || !owner.drop || !owner.mapPinnedPage
		|| !owner.stillUsable || !validCopyMemoryPolicy(policy)) return B_BAD_VALUE;
	const auto bytes=data*sizeof(VmBinding);
	auto* binding=static_cast<VmBinding*>(malloc(bytes));
	if (!binding) return B_NO_MEMORY;
	const auto result=[&]() -> status_t {
		for (unsigned i=0;i<data;++i) {
			auto page=requested[i];
			if (!validDmaPage(page.va)) return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) if (binding[j].va==page.va) return B_BAD_VALUE;
			binding[i]={page.va,{},page.writable};
		}
		if (!owner.hold(owner.cookie)) return B_NOT_ALLOWED;
		fOwner=owner;
		const unsigned total=data+tables;
		void* cpu=nullptr;
		const auto area=create_area("n150 render VM pinned BOs and tables",&cpu,
			B_ANY_KERNEL_ADDRESS,total*kGpuPage,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if (area<0) return area;
		fArea=area;
		uint64_t dma[kPpgttMaxBindings+kPpgttMaxTables]{};
		if (!mapPinnedPages(cpu,total,owner,policy,dma) || !owner.stillUsable(owner.cookie))
			return B_BAD_DATA;
		for (unsigned i=0;i<total;++i) {
			auto* page=reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(cpu)+i*kGpuPage);
			fPages[i]={page,dma[i]};
			if (i>=tables) {
				fillPage(page,0);
				binding[i-tables].page=fPages[i];
			}
		}
		unsigned used=0;
		if (!buildAddressSpace(fPages,tables,binding,data,pat,policy.device.ranges,
				policy.device.count,fRoot,used) || !owner.stillUsable(owner.cookie)) return B_BAD_DATA;
		fTables=tables; fData=data;
		return B_OK;
	}();
	free(binding);
	if (result!=B_OK && clear()!=B_OK) return B_BUSY;
	return result;
}
bool PinnedAddressSpace::validBuffer(unsigned slot,size_t off,size_t bytes) const
{
	return fRoot && !fLost && slot<fData && bytes && off<kGpuPage && bytes<=kGpuPage-off
		&& fOwner.stillUsable(fOwner.cookie);
}
bool PinnedAddressSpace::writeBuffer(unsigned slot,size_t off,const void* src,size_t size)
{
	if (!src || fAttempted || !validBuffer(slot,off,size)) return false;
	memcpy(reinterpret_cast<uint8_t*>(fPages[fTables+slot].cpu)+off,src,size);
	return fOwner.stillUsable(fOwner.cookie);
}
bool PinnedAddressSpace::publishRoot(uint64_t& out)
{
	if (!fRoot || fAttempted || fLost || !fOwner.stillUsable(fOwner.cookie)) return false;
	for (unsigned at=0;at<fTables+fData;) {
		const unsigned remaining=fTables+fData-at,n=remaining>32 ? 32 : remaining;
		if (!syncPinnedCpuPages(fPages+at,n) || !fOwner.stillUsable(fOwner.cookie)) return false;
		at+=n;
	}
	fAttempted=true;
	out=fRoot;
	return true;
}
bool PinnedAddressSpace::retired(bool switchedAway,bool ordered)
{
	if (!fAttempted || fLost || fRetired) return false;
	if (!fOwner.stillUsable(fOwner.cookie)) { fLost=true; return false; }
	if (!switchedAway || !ordered) return false;
	for (unsigned at=0;at<fData;) {
		const unsigned remaining=fData-at,n=remaining>32 ? 32 : remaining;
		if (!syncPinnedCpuPages(fPages+fTables+at,n) || !fOwner.stillUsable(fOwner.cookie)) {
			fLost=true;
			return false;
		}
		at+=n;
	}
	return fRetired=true;
}
bool PinnedAddressSpace::readBuffer(unsigned slot,size_t off,void* dst,size_t size)
{
	if (!dst || (fAttempted && !fRetired) || !validBuffer(slot,off,size)) return false;
	memcpy(dst,reinterpret_cast<const uint8_t*>(fPages[fTables+slot].cpu)+off,size);
	return fOwner.stillUsable(fOwner.cookie);
}
int32_t PinnedAddressSpace::clear()
{
	if (fLost || (fAttempted && !fRetired)) return B_BUSY;
	if (fOwner.drop) {
		if (!fOwner.drop(fOwner.cookie)) return B_BUSY;
		fOwner={};
	}
	fRoot=0; fTables=0; fData=0;
	if (fArea>=0) {
		const auto status=delete_area(fArea);
		if (status!=B_OK) return status;
		fArea=-1;
	}
	for (auto& page:fPages) page={};
	fAttempted=fRetired=fLost=false;
	return B_OK;
}
}
