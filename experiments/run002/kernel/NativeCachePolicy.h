// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_CACHE_POLICY_H
#define RENKU_RUN002_NATIVE_CACHE_POLICY_H
#include "PrivatePpgtt.h"
#include "CachePolicyEvidence.h"
namespace n150_copy {
constexpr unsigned kInvalidBcsPat=4;
struct BcsCacheWords {
	uint32_t globalMocs3,pat[4],l3Pair;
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
		for (unsigned p=3;p>0;--p)
			if (usable(p) && again.usable(p)) return p;
		return kInvalidBcsPat;
	}
};
struct CachePolicyIo {
	void* cookie=nullptr;
	void (*pageState)(void*,uint64_t,bool&,uint32_t&)=nullptr;
	int32_t (*map)(void*,const char*,uint64_t,size_t,unsigned,unsigned,void**)=nullptr;
	int32_t (*unmap)(void*,int32_t)=nullptr;
	uint32_t (*read32)(void*,const volatile uint32_t*,unsigned)=nullptr;
};
struct CachePowerGuard {
	void* cookie=nullptr;
	bool (*held)(void*,uint64_t)=nullptr;
	void (*diagnostic)(void*,uint64_t,const CachePolicyDiagnostic&)=nullptr;
	CachePolicyIo io{};
};
class NativeCachePolicy {
public:
	explicit NativeCachePolicy(CachePowerGuard owner) : fOwner(owner) {}
	NativeCachePolicy(const NativeCachePolicy&)=delete;
	NativeCachePolicy& operator=(const NativeCachePolicy&)=delete;
	int32_t open(uint64_t,DmaRange);
	bool live(uint64_t);
	bool privatePat(uint64_t,unsigned&);
	int32_t close();
	const CachePolicyDiagnostic& diagnostic() const { return fDiagnostic; }
private:
	void publish() const;
	void fail(uint32_t,uint32_t,uint32_t,int32_t);
	void cleanupResult(int32_t);
	bool held(uint64_t);
	bool pageState(uint64_t,bool&,uint32_t&);
	int32_t mapArea(const char*,uint64_t,void**);
	int32_t unmapArea(int32_t);
	uint32_t read32(const volatile uint32_t*,unsigned) const;
	void diagnoseWords(const BcsCacheWords&,const BcsCacheWords&,unsigned);
	CachePolicyDiagnostic fDiagnostic{};
	const CachePowerGuard fOwner;
	uint64_t fEpoch=0;
	int32_t fAreas[2]{-1,-1};
	void* fView[2]{};
	unsigned fPat=kInvalidBcsPat;
	bool fSeen=false,fLost=false;
};
}
#endif
