// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PINNED_ADDRESS_SPACE_H
#define RENKU_RUN002_PINNED_ADDRESS_SPACE_H
#include "PinnedCopyMemory.h"
#include "PpgttAddressSpace.h"
namespace n150_copy {
struct NativeVmPage {
	uint64_t va;
	bool writable;
};
// Kernel-owned, bounded initial render VM. No external pages or arbitrary
// submissions. The owner must serialize every call and retain this object
// until retirement or reboot; there is no automatic free in the destructor.
class PinnedAddressSpace {
public:
	PinnedAddressSpace()=default;
	PinnedAddressSpace(const PinnedAddressSpace&)=delete;
	PinnedAddressSpace& operator=(const PinnedAddressSpace&)=delete;
	int32_t create(DmaOwner,const CopyMemoryPolicy&,const NativeVmPage*,
		unsigned dataPages,unsigned tablePages,unsigned pat);
	bool writeBuffer(unsigned slot,size_t offset,const void* source,size_t size);
	bool publishRoot(uint64_t& root); // immediately before possible HW publication
	bool retired(bool contextSwitchedAway,bool gpuWritebackComplete);
	bool readBuffer(unsigned slot,size_t offset,void* target,size_t size);
	int32_t clear();
private:
	bool validBuffer(unsigned,size_t,size_t) const;
	DmaOwner fOwner{};
	int32_t fArea=-1;
	uint64_t fRoot=0;
	DmaPage fPages[kPpgttMaxBindings+kPpgttMaxTables]{};
	unsigned fTables=0,fData=0;
	bool fAttempted=false,fRetired=false,fLost=false;
};
}
#endif
