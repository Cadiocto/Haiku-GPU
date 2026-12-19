// SPDX-License-Identifier: MIT
#include "NativeCache.h"

namespace n150_copy {
bool syncPinnedCpuPages(const DmaPage* pages,size_t count)
{
#if defined(__x86_64__)
	if (!pages || !count || count>32) return false;
	for (size_t i=0;i<count;++i) {
		const auto at=reinterpret_cast<uintptr_t>(pages[i].cpu);
		if (!at || (at&4095) || at>UINTPTR_MAX-4095 || !validDmaPage(pages[i].dma))
			return false;
		for (size_t j=0;j<i;++j)
			if (pages[i].cpu==pages[j].cpu || pages[i].dma==pages[j].dma) return false;
	}
	uint32_t a,b,c,d;
	asm volatile("cpuid" : "=a"(a),"=b"(b),"=c"(c),"=d"(d) : "a"(1),"c"(0));
	// CPUID leaf 1: CLFLUSH and the 8-byte units of coherence line size.
	if (!(d & (1u<<19)) || ((b>>8)&255)!=8) return false;
	asm volatile("mfence" ::: "memory");
	for (size_t i=0;i<count;++i) {
		const auto* page=reinterpret_cast<const uint8_t*>(pages[i].cpu);
		for (size_t line=0;line<kGpuPage;line+=64)
			asm volatile("clflush (%0)" :: "r"(page+line) : "memory");
	}
	asm volatile("mfence" ::: "memory");
	return true;
#else
	(void)pages; (void)count;
	return false;
#endif
}
bool syncPinnedVtdTables(void* base,size_t count)
{
#if defined(__x86_64__)
	const auto at=reinterpret_cast<uintptr_t>(base);
	if (!at || (at&4095) || !count || count>130
		|| at>UINTPTR_MAX-count*kGpuPage+1) return false;
	uint32_t a,b,c,d;
	asm volatile("cpuid" : "=a"(a),"=b"(b),"=c"(c),"=d"(d) : "a"(1),"c"(0));
	if (!(d & (1u<<19)) || ((b>>8)&255)!=8) return false;
	asm volatile("mfence" ::: "memory");
	for (size_t line=0;line<count*kGpuPage;line+=64)
		asm volatile("clflush (%0)" :: "r"(at+line) : "memory");
	asm volatile("mfence" ::: "memory");
	return true;
#else
	(void)base; (void)count; return false;
#endif
}
}
