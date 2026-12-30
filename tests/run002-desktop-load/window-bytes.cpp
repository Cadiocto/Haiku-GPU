// SPDX-License-Identifier: MIT
// Host-only bounds and registration test for the actual app_server comparisons.
#include "N150FrameClient.cpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <sys/mman.h>
#include <vector>

using namespace n150_render;

static void bounds()
{
	const size_t page=sysconf(_SC_PAGESIZE);
	assert(page>=4096);
	auto* p=static_cast<uint8_t*>(mmap(nullptr,page*5,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
	assert(p!=MAP_FAILED);
	for (unsigned i:{1,3}) assert(!mprotect(p+i*page,page,PROT_READ|PROT_WRITE));
	for (size_t n=0;n<260;++n) {
		for (unsigned edge=0;edge<2;++edge) {
			auto* a=p+page+(edge ? 0:page-n);
			auto* b=p+page*3+(edge ? page-n:0);
			memset(a,0,n);
			memset(b,0,n);
			assert(zeroGuard(a,n) && equalBytes<false>(a,b,n));
			for (size_t i=0;i<n;++i) {
				a[i]=uint8_t(1u<<(i%8));
				assert(!zeroGuard(a,n) && !equalBytes<false>(a,b,n));
				b[i]=a[i];
				assert(equalBytes<false>(a,b,n));
				b[i]=a[i]=0;
			}
			for (size_t i=0;i<n;++i) a[i]=b[i]=uint8_t(i*29+7);
			assert(equalBytes<false>(a,b,n) && (!n || !zeroGuard(a,n)));
		}
	}
	assert(!munmap(p,page*5));
	printf("PASS window comparisons 0..259, both page edges, one-bit error at every offset GPU=NOT_RUN\n");
}

#ifdef TIMING
extern "C" int renku_memcmp(const void*,const void*,size_t);
static constexpr size_t width=959*4,pitch=1920*4,rows=639;
static constexpr uint8_t reference[16384]={};
template<bool current>
static bool testRows(const uint8_t* a,const uint8_t* b)
{
	for (size_t y=0;y<rows;++y) {
		const auto* left=a+y*pitch;
		const auto* right=b+y*pitch+4;
		if constexpr (current) {
			if (!zeroGuard(right+width,pitch-width) || !equalBytes<false>(left,right,width))
				return false;
		} else if (renku_memcmp(right+width,reference,pitch-width)
			|| renku_memcmp(left,right,width)) return false;
	}
	return true;
}
static void timing()
{
	std::vector<uint8_t> a(pitch*rows), b(pitch*rows+4);
	for (size_t y=0;y<rows;++y)
		for (size_t x=0;x<width;++x) b[y*pitch+4+x]=a[y*pitch+x]=uint8_t(x+y);
	for (bool current:{false,true}) {
		double samples[31]{};
		for (auto& sample:samples) {
			const auto begin=std::chrono::steady_clock::now();
			assert(current ? testRows<true>(a.data(),b.data()):testRows<false>(a.data(),b.data()));
			sample=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count();
			a[0]=++b[4];
		}
		std::sort(samples,samples+31);
		printf("WINDOW_COMPARE model=%s shift=4 pitch=7680 rows=639 p50_us=%.1f p95_us=%.1f GPU=NOT_RUN\n",
			current ? "client":"pinned_libroot",samples[15],samples[29]);
	}
}
#endif
int main()
{
	bounds();
#ifdef TIMING
	timing();
#endif
}
