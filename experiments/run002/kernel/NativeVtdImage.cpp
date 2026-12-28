// SPDX-License-Identifier: MIT
#include "NativeVtdImage.h"
#include "VtdPredecessor.h"

namespace n150_copy {
status_t NativeVtdImage::prepare(const VtdSlMap* maps,size_t count,
	unsigned hostBits,uint16_t domain,uint64_t keepPage,const VtdPredecessor* predecessor,
	VtdAw aw,const DmaRange* denied,size_t exclusions)
{
	static_assert(B_PAGE_SIZE==4096);
	if (fArea>=0) return B_BUSY;
	if (domain<2) return B_BAD_VALUE;
	const size_t capacity=vtdSlTableCount(maps,count,hostBits,aw);
	if (!capacity || exclusions>64 || (exclusions && !denied)) return B_BAD_VALUE;
	for (size_t j=0;j<exclusions;++j) {
		const auto& r=denied[j];
		const auto limit=UINT64_C(1)<<hostBits;
		if (!r.bytes || r.start>=limit || r.bytes>limit-r.start) return B_BAD_VALUE;
	}
	void* cpu=nullptr;
	const size_t total=capacity+2;
	const area_id a=create_area("N150 detached VT-d page tables",&cpu,B_ANY_KERNEL_ADDRESS,
		total*B_PAGE_SIZE,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (a<0) return a;
	fArea=a;
	VtdSlPage tables[kVtdSlMaxTables+2]{};
	const auto fail=[&] { return discard()==B_OK ? B_BAD_DATA : B_BUSY; };
	if (!cpu) return fail();
	uint64_t* const words=static_cast<uint64_t*>(cpu);
	for (size_t i=0;i<total;++i) {
		auto* at=words+i*(B_PAGE_SIZE/sizeof(uint64_t));
		physical_entry entry{};
		if (get_memory_map(at,B_PAGE_SIZE,&entry,1)!=B_OK || entry.size!=B_PAGE_SIZE
			|| !entry.address || entry.address==keepPage || (entry.address&4095)
			|| (predecessor && predecessor->contains(entry.address))
			|| entry.address>=(UINT64_C(1)<<hostBits)) return fail();
		for (size_t j=0;j<exclusions;++j)
			if (intersectsDmaPage(entry.address,denied[j])) return fail();
		for (size_t j=0;j<i;++j)
			if (tables[j].physical==entry.address) return fail();
		if (i>=capacity)
			for (size_t j=0;j<count;++j)
				if (vtdSlContainsPage(maps[j],entry.address)) return fail();
		tables[i]={at,entry.address};
	}
	VtdSlImage sl{};
	if (!buildVtdSecondLevel(tables,capacity,maps,count,hostBits,sl,aw)
		|| !buildVtdDedicatedRoot(tables[capacity],tables[capacity+1],sl,hostBits,domain))
		return fail();
	fCpu=cpu; fPages=total; fRoot=tables[capacity].physical; fAw=sl.aw;
	return B_OK;
}
status_t NativeVtdImage::discard()
{
	if (fPublished) return B_BUSY;
	if (fArea<0) return B_OK;
	const auto status=delete_area(fArea);
	if (status==B_OK) { fArea=-1; fCpu=nullptr; fPages=0; fRoot=0; fAw=VtdAw::Invalid; }
	return status;
}
}
