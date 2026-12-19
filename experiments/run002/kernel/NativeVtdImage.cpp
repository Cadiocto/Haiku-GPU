// SPDX-License-Identifier: MIT
#include "NativeVtdImage.h"

namespace n150_copy {
status_t NativeVtdImage::prepare(const VtdSlMap* maps,size_t count,
	unsigned hostBits,uint16_t domain)
{
	static_assert(B_PAGE_SIZE==4096);
	if (fArea>=0) return B_BUSY;
	if (!maps || !count || count>4096 || hostBits<39 || hostBits>52 || domain<2)
		return B_BAD_VALUE;
	size_t capacity=1;
	for (size_t i=0;i<count;++i) {
		if (!i || (maps[i-1].iova>>30)!=(maps[i].iova>>30)) ++capacity;
		if (!i || (maps[i-1].iova>>21)!=(maps[i].iova>>21)) ++capacity;
		if (capacity>128) return B_BAD_VALUE;
	}
	void* cpu=nullptr;
	const size_t total=capacity+2;
	const area_id a=create_area("N150 detached VT-d page tables",&cpu,B_ANY_KERNEL_ADDRESS,
		total*B_PAGE_SIZE,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (a<0) return a;
	fArea=a;
	VtdSlPage tables[130]{};
	const auto fail=[&] { return discard()==B_OK ? B_BAD_DATA : B_BUSY; };
	if (!cpu) return fail();
	uint64_t* const words=static_cast<uint64_t*>(cpu);
	for (size_t i=0;i<total;++i) {
		auto* at=words+i*(B_PAGE_SIZE/sizeof(uint64_t));
		physical_entry entry{};
		if (get_memory_map(at,B_PAGE_SIZE,&entry,1)!=B_OK || entry.size!=B_PAGE_SIZE
			|| !entry.address || (entry.address&4095)
			|| entry.address>=(UINT64_C(1)<<hostBits)) return fail();
		for (size_t j=0;j<i;++j)
			if (tables[j].physical==entry.address) return fail();
		if (i>=capacity)
			for (size_t j=0;j<count;++j)
				if (entry.address==maps[j].physical) return fail();
		tables[i]={at,entry.address};
	}
	VtdSlImage sl{};
	if (!buildVtdSecondLevel(tables,capacity,maps,count,hostBits,sl)
		|| !buildVtdDedicatedRoot(tables[capacity],tables[capacity+1],sl,hostBits,domain))
		return fail();
	return B_OK;
}
status_t NativeVtdImage::discard()
{
	if (fArea<0) return B_OK;
	const auto status=delete_area(fArea);
	if (status==B_OK) fArea=-1;
	return status;
}
}
