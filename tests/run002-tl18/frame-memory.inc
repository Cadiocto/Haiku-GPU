// SPDX-License-Identifier: MIT
// Linux memory provider only. Real PPGTT and VT-d builders use these pages.
namespace frameMock {
void* mailbox=nullptr;
constexpr uint64_t base=0x20000000, stride=0x2000000;
void* mem[4]{};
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
