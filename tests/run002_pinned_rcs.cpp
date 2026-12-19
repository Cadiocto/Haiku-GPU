// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/PinnedRcsMemory.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[kGpuPage*kRcsVmPages];
static bool refs, area, blockDrop, unusable;
static int failMap=-1;
static unsigned mappings;
area_id create_area(const char*,void** out,unsigned spec,size_t n,unsigned flags,unsigned protection)
{
	assert(refs && !area && spec == B_ANY_KERNEL_ADDRESS && n == sizeof(bytes)
		&& flags == B_FULL_LOCK && protection == (B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*out=bytes;
	area=true;
	return 17;
}
status_t delete_area(area_id id)
{
	assert(id==17 && !refs && area);
	area=false;
	return B_OK;
}
int32_t get_memory_map(const void* p,size_t bytesIn,physical_entry* entry,int32_t count)
{
	assert(refs && area && bytesIn==4096 && count==1);
	*entry={0xc00000+uint64_t(static_cast<const uint8_t*>(p)-bytes),bytesIn};
	return B_OK;
}
static bool hold(void*) { if (refs) return false; return refs=true; }
static bool map(void*,uint64_t phys,uint64_t& dma)
{
	const unsigned i=mappings++;
	dma=phys+0x1000000;
	return int(i)!=failMap;
}
static bool drop(void*) { if (blockDrop) return false; refs=false; return true; }
static bool live(void*) { return refs && !unusable; }
static bool sync(const DmaPage* pages,size_t count)
{
	assert(count==kRcsVmPages || count==2);
	assert(reinterpret_cast<const uint8_t*>(pages[0].cpu)==bytes
		+(count==2 ? kRcsTargetPage*kGpuPage : 0));
	return refs && area;
}

int main()
{
	const DmaOwner owner{nullptr,hold,map,drop,live};
	const DmaRange foreign{0x600000,4096};
	const CopyMemoryPolicy policy{{&foreign,1,kVaLimit},{&foreign,1,kVaLimit}};
	PinnedRcsMemory memory;
	for (unsigned variant=0;variant<4;++variant) {
		mappings=0;
		assert(memory.stage(owner,policy,3,variant,23,0xf1023b45)==B_OK && memory.staged());
		assert(refs && area && mappings==kRcsVmPages);
		const auto* output=reinterpret_cast<const uint32_t*>(bytes+14*kGpuPage);
		for (unsigned p=0;p<1024;++p) assert(output[p]==kRcsPoison);
		const auto* batch=reinterpret_cast<const uint32_t*>(bytes+8*kGpuPage);
		const auto* marker=reinterpret_cast<const uint32_t*>(bytes+15*kGpuPage);
		assert(batch[318]==0x407008 && batch[320]==0xf1023b45 && batch[324]==0x407000
			&& batch[326]==23 && batch[328]==0x05000000);
		assert(checkRcsProof(output,marker,variant,23,0xf1023b45,false,false)==RcsCheck::Pending);
		uint32_t withReceipt[]{23,~23U,0xf1023b45,~0xf1023b45U};
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,false)==RcsCheck::Pending);
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,true)==RcsCheck::PixelMismatch);
		withReceipt[1]^=1;
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,true)==RcsCheck::Pending);
		assert(memory.stage(owner,policy,3,variant,23,0xf1023b45)==B_BUSY);
		RcsNativeView view{};
		assert(!memory.arm(view,nullptr) && memory.arm(view,sync)
			&& view.batchVa==kRcsBase && view.root==0x1c00000);
		assert(memory.retire(false,true,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		assert(memory.retire(true,true,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		withReceipt[1]^=1;
		memcpy(bytes+kRcsReceiptPage*kGpuPage,withReceipt,sizeof(withReceipt));
		assert(memory.retire(true,true,sync)==RcsCheck::PixelMismatch);
		assert(memory.clear()==B_OK && !memory.staged() && !refs && !area);
	}
	for (unsigned i=0;i<kRcsVmPages;++i) {
		failMap=i;
		mappings=0;
		memset(bytes,0x33,sizeof(bytes));
		assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BAD_DATA && !memory.staged());
		for (auto b:bytes) assert(b==0x33);
		assert(!area && !refs);
	}
	failMap=-1;
	unusable=true;
	blockDrop=true;
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BUSY && !memory.staged() && area && refs);
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BUSY && area && refs);
	blockDrop=false;
	assert(memory.clear()==B_OK && !area && !refs);
	puts("PASS: RCS native pinned staging fixture (four variants, 16 partial failures, retained teardown), no shader execution");
}
