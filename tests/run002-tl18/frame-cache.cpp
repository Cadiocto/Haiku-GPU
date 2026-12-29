// SPDX-License-Identifier: MIT
// Linux CPU only. Exercise the real cache helpers on ordinary WB RAM
// between guard pages. No MMIO, pinned kernel pages or device access.
#include "kernel/NativeCache.h"
#include "LargeBlt.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/mman.h>
#ifdef __x86_64__
#include <cpuid.h>
#endif

using namespace n150_copy;

#ifdef __x86_64__
namespace {
constexpr unsigned n=128;
constexpr size_t pixels=2*kFrameBytes;
uint64_t clockNs()
{
	timespec t{};
	assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);
	return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
}

void measure(uint8_t* mem)
{
	uint64_t wall[2][n]{};
	for (unsigned iteration=0;iteration<n+4;++iteration) {
		for (unsigned pass=0;pass<2;++pass) {
			const auto use=pass^(iteration%2);
			const auto pattern=uint8_t(41*iteration+pass);
			memset(mem,pattern,pixels);
			const auto sync=use ? syncPinnedFrame:syncPinnedVtdTables;
			const auto start=clockNs();
			for (unsigned side=0;side<2;++side) {
				auto* base=mem+side*kFrameBytes;
				for (size_t i=0;i<kFramePages;i+=128)
					assert(sync(base+i*kGpuPage,std::min<size_t>(128,kFramePages-i)));
			}
			const auto dt=clockNs()-start;
			if (iteration>=4) wall[use][iteration-4]=dt;
			// Check both edges of every line outside the timed section.
			for (size_t i=0;i<pixels;i+=64)
				assert(mem[i]==pattern && mem[i+63]==pattern);
		}
	}
	for (unsigned use=0;use<2;++use) {
		auto* t=wall[use];
		std::sort(t,t+n);
		printf("path=%s bytes=%zu n=%u wall_us_p50_p95_p99=",use ? "frame":"legacy",pixels,n);
		for (unsigned p:{50u,95u,99u})
			printf("%s%.1f",p==50 ? "":"/",t[(n*p+99)/100-1]/1000.);
		puts("");
	}
}
}
#endif

int main(int argc,char** argv)
{
#ifdef __x86_64__
	unsigned a,b,c,d;
	const bool ok=__get_cpuid(1,&a,&b,&c,&d) && (d&(1u<<19)) && ((b>>8)&255)==8;
	const bool opt=ok && __get_cpuid_count(7,0,&a,&b,&c,&d) && (b&bit_CLFLUSHOPT);
	auto* p=static_cast<uint8_t*>(mmap(nullptr,pixels+2*kGpuPage,PROT_NONE,
		MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
	assert(p!=MAP_FAILED);
	auto* data=p+kGpuPage;
	assert(mprotect(data,pixels,PROT_READ|PROT_WRITE)==0);
	assert(!syncPinnedFrame(nullptr,1) && !syncPinnedFrame(data+1,1)
		&& !syncPinnedFrame(data,0) && !syncPinnedFrame(data,129)
		&& !syncPinnedFrame(data,SIZE_MAX)
		&& !syncPinnedFrame(reinterpret_cast<void*>(UINTPTR_MAX-4095),2));
	for (size_t count:{1,17,74,127,128}) {
		auto* end=data+pixels-count*kGpuPage;
		memset(end,0x59,count*kGpuPage);
		assert(syncPinnedFrame(end,count)==ok);
		for (size_t i=0;i<count*kGpuPage;++i) assert(end[i]==0x59);
	}
	printf("PASS CPU frame cache CLFLUSH=%d CLFLUSHOPT=%d 6 refusals 5 guarded spans GPU=NOT_RUN\n",
		int(ok),int(opt));
	if (ok && argc==2 && !strcmp(argv[1],"--measure")) measure(data);
	assert(!munmap(p,pixels+2*kGpuPage));
#else
	(void)argc; (void)argv;
	assert(!syncPinnedFrame(nullptr,1));
#endif
}
