// SPDX-License-Identifier: MIT
// Linux memory provider only. Real PPGTT and VT-d builders use these pages.
namespace frameMock {
constexpr uint64_t base=0x20000000, stride=0x2000000;
void* mem[4]{};
#ifdef N150_DESKTOP_RCS
// Physical memory and VM hooks only. Production code builds the shared
// VT-d tables and is responsible for the entire pin/restore lifetime.
constexpr unsigned peers=2+n150_media::AvcLayout::Count;
#if defined(N150_TEST_IRIS_OWNER) || defined(N150_TEST_NO_POLICY)
constexpr unsigned capacity=peers+3;
#else
constexpr unsigned capacity=peers;
#endif
#ifdef N150_TEST_NO_POLICY
unsigned extraCount=peers; // The separate board child also reserves Iris.
#else
constexpr unsigned extraCount=capacity;
#endif
void* extra[capacity]{};
size_t length[capacity]{};
unsigned nExtra=0;
constexpr unsigned output=1+n150_media::AvcLayout::Output;
constexpr uint64_t peerPhysical(unsigned i)
{
	// Three UHD Main10 images exceed the old 64 MiB reservation.
	return base+(2*i+8+unsigned(i>output))*stride;
}
area_id reserve(void** out,size_t n,bool rcs)
{
	assert(nExtra<extraCount && rcs==(!nExtra) && n && n<peerPhysical(nExtra+1)-peerPhysical(nExtra) && !(n&4095));
	if (rcs) assert(n==34*4096);
	*out=extra[nExtra]=aligned_alloc(4096,n);
	assert(*out);
	memset(*out,0xdc,n);
	length[nExtra]=n;
	return 70+nExtra++;
}
bool mapped(const void* ptr,uint64_t& pa)
{
	for (unsigned i=0;i<nExtra;++i) {
		const auto off=uintptr_t(ptr)-uintptr_t(extra[i]);
		if (extra[i] && off<length[i] && !(off&4095)) {
			pa=peerPhysical(i)+off;
			return true;
		}
	}
	return false;
}
#endif
constexpr size_t sizes[]={kFrameTables*kGpuPage,kFrameBytes,kFrameBytes,DesktopFrames::storage};
area_id make(void** out,size_t bytes,bool shadow)
{
	unsigned i=0;
	while (i<4 && mem[i]) ++i;
	assert(i<4 && shadow==(i==3) && sizes[i]==bytes);
	*out=mem[i]=aligned_alloc(4096,bytes);
	assert(*out);
	memset(*out,0xbb,bytes);
	return 60+i;
}
unsigned find(const void* ptr,size_t n,uint64_t& pa)
{
	for (unsigned i=0;i<4;++i) {
		const auto off=uintptr_t(ptr)-uintptr_t(mem[i]);
		if (mem[i] && off<sizes[i] && n<=sizes[i]-off) {
			pa=base+i*stride+off;
			return i;
		}
	}
	return 4;
}
uint64_t* translate(uint64_t leaf,bool write)
{
	if (!(leaf&1) || (write && !(leaf&2))) return nullptr;
	const auto off=(leaf&~UINT64_C(4095))-base;
	const auto i=off/stride;
	if (i>=3 || !mem[i] || off%stride>=sizes[i]) return nullptr;
	assert((leaf&4095)==(i==2 ? 3u:1u));
	return reinterpret_cast<uint64_t*>(uintptr_t(mem[i])+off%stride);
}
}

#ifdef N150_TEST_DRAWING
// Instrument only the actual DMA destination -> CPU verification arena
// copies in the joined Linux fixture. No counting hooks in kernel code.
namespace frameMock {
uint64_t captured=0,cleared=0,staged=0;
bool corruptCapture=false;
}
extern "C" void* __real_memset(void*,int,size_t);
extern "C" void* __wrap_memset(void* to,int value,size_t bytes)
{
	const auto* shadow=frameMock::mem[3];
	if (shadow && !value) {
		const auto write=uintptr_t(to)-uintptr_t(shadow);
		if (write<3*kFrameBytes) {
			assert(write<kFrameBytes || write>=2*kFrameBytes);
			assert(bytes<=kFrameBytes-write%kFrameBytes);
			frameMock::cleared+=bytes;
		}
	}
	return __real_memset(to,value,bytes);
}
extern "C" void* __real_memcpy(void*,const void*,size_t);
extern "C" void* __wrap_memcpy(void* to,const void* from,size_t bytes)
{
	const auto* dma=frameMock::mem[2];
	const auto* shadow=frameMock::mem[3];
	if (dma && shadow) {
		// Measure actual writes to both DMA pixel images, including
		// restoration of regions no longer used by a moved window.
		if (uintptr_t(from)-uintptr_t(shadow)<3*kFrameBytes) {
			for (unsigned i:{1u,2u}) {
				const auto offset=uintptr_t(to)-uintptr_t(frameMock::mem[i]);
				if (offset>=kFrameBytes) continue;
				assert(bytes && bytes<=kFrameBytes-offset);
				frameMock::staged+=bytes;
			}
		}
		const auto read=uintptr_t(from)-uintptr_t(dma);
		const auto write=uintptr_t(to)-uintptr_t(shadow);
		if (read<kFrameBytes && write<DesktopFrames::storage) {
			assert(bytes && bytes<=kFrameBytes-read);
			assert(write==read || write==2*kFrameBytes+read);
			frameMock::captured+=bytes;
			if (frameMock::corruptCapture) {
				frameMock::corruptCapture=false;
				__real_memcpy(to,from,bytes);
				static_cast<uint8_t*>(to)[bytes-1]^=1;
				return to;
			}
		}
	}
	return __real_memcpy(to,from,bytes);
}
#endif
