// SPDX-License-Identifier: MIT
// Linux memory provider only. Real PPGTT and VT-d builders use these pages.
namespace frameMock {
constexpr uint64_t base=0x20000000, stride=0x2000000;
void* mem[4]{};
#ifdef N150_DESKTOP_RCS
// Physical memory and VM hooks only. Production code builds the shared
// VT-d tables and is responsible for the entire pin/restore lifetime.
constexpr unsigned peers=2+n150_media::AvcLayout::Count;
#ifdef N150_TEST_IRIS_OWNER
constexpr unsigned extraCount=peers+3;
#else
constexpr unsigned extraCount=peers;
#endif
void* extra[extraCount]{};
size_t length[extraCount]{};
unsigned nExtra=0;
area_id reserve(void** out,size_t n,bool rcs)
{
	assert(nExtra<extraCount && rcs==(!nExtra) && n && n<stride && !(n&4095));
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
			pa=base+(i+8)*stride+off;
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
