// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_CACHE_POLICY_H
#define RENKU_RUN002_NATIVE_CACHE_POLICY_H
#include "PrivatePpgtt.h"
namespace n150_copy {
constexpr unsigned kInvalidBcsPat=4;
struct BcsCacheWords {
	uint32_t globalMocs3,pat[4],l3Pair;
	// The command stream selects MOCS3, and its GGTT control pages use
	// PAT0. Neither index may change without requalifying those encoders.
	bool fixedPolicy() const
	{
		return globalMocs3==5 && pat[0]==3
			&& l3Pair!=UINT32_MAX && (l3Pair>>16)==0x10;
	}
	bool usable(unsigned p) const
	{
		return p>0 && p<kInvalidBcsPat && fixedPolicy() && pat[p]==0;
	}
	unsigned select(const BcsCacheWords& again) const
	{
		// Prefer the i915 index when firmware used that layout. Only
		// the private PPGTT surface leaves encode the selected index.
		for (unsigned p=3;p>0;--p)
			if (usable(p) && again.usable(p)) return p;
		return kInvalidBcsPat;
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
	bool privatePat(uint64_t,unsigned&);
	int32_t close();
private:
	const CachePowerGuard fOwner;
	uint64_t fEpoch=0;
	int32_t fAreas[2]{-1,-1};
	void* fView[2]{};
	unsigned fPat=kInvalidBcsPat;
	bool fSeen=false,fLost=false;
};
}
#endif
