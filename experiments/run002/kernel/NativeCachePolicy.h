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
		return globalMocs3==0x05 && pat[0]==3 && pat[1]==1
			&& pat[2]==2 && pat[3]==0 && l3Pair==UINT32_C(0x00100030);
	}
	bool usable(unsigned p) const
	{
		// Gen12 TGL/ADL-N private PAT: 0=WB, 1=WC, 2=WT, 3=UC.
		return p==3 && fixedPolicy() && pat[p]==0;
	}
	unsigned select(const BcsCacheWords& again) const
	{
		return usable(3) && again.usable(3) ? 3 : kInvalidBcsPat;
	}
};
#ifdef N150_DESKTOP_VCS
// Observational only. Cache approval still comes from live() and the
// media profile still requires an independent qualification owner.
struct Vd0CacheObservation {
	BcsCacheWords words[2];
	uint32_t aux[2];
	unsigned pat;
	bool matches() const {
		return words[0].usable(pat) && words[1].usable(pat) && !aux[0] && !aux[1];
	}
};
#endif
struct CachePolicyIo {
	void* cookie=nullptr;
	void (*pageState)(void*,uint64_t,bool&,uint32_t&)=nullptr;
	int32_t (*map)(void*,const char*,uint64_t,size_t,unsigned,unsigned,void**)=nullptr;
	int32_t (*unmap)(void*,int32_t)=nullptr;
	uint32_t (*read32)(void*,const volatile uint32_t*,unsigned)=nullptr;
	bool (*write32)(void*,volatile uint32_t*,unsigned,uint32_t)=nullptr;
};
struct CachePowerGuard {
	void* cookie=nullptr;
	bool (*held)(void*,uint64_t)=nullptr;
	void (*diagnostic)(void*,uint64_t,const CachePolicyDiagnostic&)=nullptr;
	bool (*quiesce)(void*,uint64_t)=nullptr;
	bool (*quiesced)(void*,uint64_t)=nullptr;
	bool (*unquiesce)(void*,uint64_t)=nullptr;
	CachePolicyIo io{};
	int32_t (*primary)(void*)=nullptr;
	bool (*enter)(void*,uint64_t,bool recovery)=nullptr;
	bool (*leave)(void*,uint64_t,bool recovery)=nullptr;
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
#ifdef N150_DESKTOP_VCS
	bool observeVd0(uint64_t,Vd0CacheObservation&) const;
#endif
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
	bool write32(volatile uint32_t*,unsigned,uint32_t,bool recovery=false);
	bool recover();
	bool quiesce();
	bool resume();
	bool snapshotTables();
	bool programTables();
	bool restoreTables();
	void diagnoseWords(const BcsCacheWords&,const BcsCacheWords&,unsigned);
	CachePolicyDiagnostic fDiagnostic{};
	const CachePowerGuard fOwner;
	uint64_t fEpoch=0;
	int32_t fAreas[2]{-1,-1};
	void* fView[2]{};
	uint32_t fSavedMocs[64]{},fSavedPat[8]{},fSavedL3[32]{};
	unsigned fPat=kInvalidBcsPat;
	// Only the attempted prefix may need rollback. Its final store may have
	// failed or read back incorrectly before programming stopped.
	unsigned fAttempted=0;
	uint32_t fLastPosted=0;
	bool fSnapshotValid=false,fQuiesceAttempted=false;
	bool fQuiesced=false,fSeen=false,fLost=false;
};
}
#endif
