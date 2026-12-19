// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PCI_SEGMENT_ZERO_H
#define RENKU_RUN002_PCI_SEGMENT_ZERO_H
#include <stddef.h>
#include <stdint.h>
namespace n150_copy {
struct Ecam0 { uint64_t base,bytes,config; };
inline uint64_t loadLe(const uint8_t* p,unsigned n)
{
	uint64_t u=0;
	for (unsigned i=0;i<n;++i) u|=uint64_t(p[i])<<(8*i);
	return u;
}
// The sole allocated host segment must be 0 and begin at root bus 0.
// Other topologies need an explicit native root/segment ownership provider.
inline bool segment0(const uint8_t* p,size_t bytes,Ecam0& out)
{
	if (!p || bytes!=60 || loadLe(p,4)!=0x4746434d || loadLe(p+4,4)!=bytes
		|| p[8]!=1 || loadLe(p+36,8) || loadLe(p+52,2) || p[54]
		|| loadLe(p+56,4)) return false;
	uint8_t sum=0;
	for (unsigned i=0;i<bytes;++i) sum+=p[i];
	const auto base=loadLe(p+44,8), len=(uint64_t(p[55])+1)<<20;
	constexpr uint64_t limit=UINT64_C(1)<<39;
	if (sum || !base || (base&((UINT64_C(1)<<20)-1)) || base>=limit || len>limit-base)
		return false;
	out={base,len,base+(UINT64_C(2)<<15)};
	return true;
}
// Linux i915 v6.6 gen11 stolen base + gen9 stolen-size decoding. Treat
// 0/0xff GMS as unsupported, not as permission to use an empty exclusion.
inline bool stolenAllocation(uint32_t ggc,uint32_t lo,uint32_t hi,
	uint64_t& base,uint64_t& bytes)
{
	const uint32_t gms=(ggc>>8)&255;
	if (!gms || gms==255 || ggc>=0xffff || lo==UINT32_MAX || hi==UINT32_MAX) return false;
	const uint64_t from=uint64_t(lo&0xfff00000U)|(uint64_t(hi)<<32);
	const uint64_t len=uint64_t(gms<0xf0 ? gms*32 : (gms-0xf0+1)*4)<<20;
	constexpr uint64_t limit=UINT64_C(1)<<39;
	if (!from || from>=limit || len>limit-from) return false;
	base=from; bytes=len;
	return true;
}
}
#endif
