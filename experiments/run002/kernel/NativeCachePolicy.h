// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_CACHE_POLICY_H
#define RENKU_RUN002_NATIVE_CACHE_POLICY_H
#include "PrivatePpgtt.h"
namespace n150_copy {
constexpr unsigned kBcsPpgttPat=3;
struct BcsCacheWords {
	uint32_t globalMocs3,pat0,pat3,l3Pair;
	// ADL Gen12 reference: LE UC|LLC = 5, L3 UC = 0x10,
	// default GGTT PAT0 WB=3, dedicated PPGTT PAT3 UC=0.
	bool baseline() const
	{
		return globalMocs3==5 && pat0==3 && pat3==0 && l3Pair!=UINT32_MAX && (l3Pair>>16)==0x10;
	}
	bool same(const BcsCacheWords& r) const
	{
		return globalMocs3==r.globalMocs3 && pat0==r.pat0
			&& pat3==r.pat3 && l3Pair==r.l3Pair;
	}
};
struct CachePowerGuard { void* cookie; bool (*held)(void*,uint64_t); };
class NativeCachePolicy {
public:
	explicit NativeCachePolicy(CachePowerGuard owner) : fOwner(owner) {}
	NativeCachePolicy(const NativeCachePolicy&)=delete;
	NativeCachePolicy& operator=(const NativeCachePolicy&)=delete;
	int32_t open(uint64_t,DmaRange);
	bool live(uint64_t);
	int32_t close();
private:
	const CachePowerGuard fOwner;
	uint64_t fEpoch=0;
	int32_t fAreas[2]{-1,-1};
	void* fView[2]{};
	bool fSeen=false,fLost=false;
};
}
#endif
