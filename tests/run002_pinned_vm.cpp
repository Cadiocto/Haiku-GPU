// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/kernel/PinnedAddressSpace.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[64*4096];
static bool pinned, held, blockDrop, valid=true;
static unsigned badPage=1000,maps,allocations;
area_id create_area(const char*,void** o,unsigned request,size_t n,unsigned pin,unsigned perms)
{
	assert(!pinned && held && n<=sizeof(bytes) && request==B_ANY_KERNEL_ADDRESS
		&& pin==B_FULL_LOCK && perms==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*o=bytes; pinned=true; ++allocations;
	return 19;
}
status_t delete_area(area_id id)
{
	assert(pinned && !held && id==19);
	pinned=false;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(pinned && n==4096 && count==1);
	const auto off=static_cast<const uint8_t*>(ptr)-bytes;
	const unsigned i=off/4096;
	*out={i==badPage ? UINT64_C(0x800000) : UINT64_C(0x900000)+uint64_t(off),4096};
	return B_OK;
}
static bool acquire(void*)
{
	assert(!held);
	held=true;
	return true;
}
static bool map(void*,uint64_t a,uint64_t& d)
{
	assert(held && pinned);
	++maps;
	d=a;
	return true;
}
static bool drop(void*)
{
	if (blockDrop) return false;
	assert(held);
	held=false;
	return true;
}
static bool check(void*) { return held && valid; }

int main()
{
	const DmaRange denied{0x800000,4096};
	const CopyMemoryPolicy policy{{&denied,1,kVaLimit},{&denied,1,kVaLimit}};
	const DmaOwner owner{nullptr,acquire,map,drop,check};
	const NativeVmPage pages[]{{0x400000,false},{0xc0000000,true}};
	const NativeVmPage alias[]{pages[0],pages[0]};
	PinnedAddressSpace s;
	assert(s.create(owner,policy,alias,2,12,0)==B_BAD_VALUE && !allocations);
	badPage=13;
	assert(s.create(owner,policy,pages,2,12,0)==B_BAD_DATA && !maps && !pinned && !held);
	badPage=1000;
	assert(s.create(owner,policy,pages,2,8,0)==B_BAD_DATA && maps==10 && !pinned);
	assert(s.create(owner,policy,pages,2,12,0)==B_OK && maps==24 && pinned && held);
	const uint32_t val=0x9d150002;
	uint32_t back=0;
	assert(!s.writeBuffer(0,4093,&val,4) && !s.writeBuffer(2,0,&val,4));
	assert(s.writeBuffer(0,4092,&val,4) && s.readBuffer(0,4092,&back,4) && back==val);
	uint64_t root=0;
	assert(s.publishRoot(root) && root==0x900000 && !s.publishRoot(root));
	assert(!s.writeBuffer(0,0,&val,4) && !s.readBuffer(0,4092,&back,4));
	assert(!s.retired(true,false) && s.clear()==B_BUSY && pinned);
	assert(s.retired(true,true) && s.readBuffer(0,4092,&back,4) && back==val);
	blockDrop=true;
	assert(s.clear()==B_BUSY && pinned && held);
	blockDrop=false;
	assert(s.clear()==B_OK && !pinned && !held);
	assert(s.create(owner,policy,pages,2,12,0)==B_OK && s.publishRoot(root));
	valid=false;
	assert(!s.retired(true,true) && s.clear()==B_BUSY && held && pinned);
	puts("PASS: native pinned multi-PD render VM, bounded upload, pin until retired, quarantine on loss");
}
