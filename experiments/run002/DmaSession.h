// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_DMA_SESSION_H
#define RENKU_RUN002_DMA_SESSION_H
#include "PinnedCopyMemory.h"
#if __has_include("kernel/CachePolicyEvidence.h")
#include "kernel/CachePolicyEvidence.h"
#else
#include "CachePolicyEvidence.h"
#endif
namespace n150_copy {
struct BcsReturn;
enum class DmaLeaseResult { Ready, Busy, Unsupported, Stale, CleanupPending };
// One trusted kernel route for one device lifetime. The copy pipeline must
// not guess a DMA route from TES or fall back after a partial acquisition.
struct DmaSession {
	void* cookie=nullptr;
	DmaLeaseResult (*acquireFn)(void*)=nullptr;
	uint64_t (*epochFn)(void*)=nullptr;
	bool (*verifyFn)(void*,uint64_t)=nullptr;
	CopyMemoryPolicy (*policyFn)(void*,uint64_t)=nullptr;
	bool (*releaseFn)(void*)=nullptr;
	DmaOwner mapping{};
	int32_t (*nativeStatusFn)(void*)=nullptr;
	void (*cleanupStatusFn)(void*,int32_t)=nullptr;
	void (*failureStatusFn)(void*,uint32_t,uint32_t,int32_t)=nullptr;
	void (*cachePolicyFn)(void*,uint64_t,const CachePolicyDiagnostic&)=nullptr;
	bool (*cacheQuiesceFn)(void*)=nullptr;
	bool (*cacheQuiescedFn)(void*)=nullptr;
	bool (*cacheResumeFn)(void*)=nullptr;
	bool (*enterFn)(void*,uint64_t,bool)=nullptr;
	bool (*leaveFn)(void*,uint64_t,bool)=nullptr;
	// Required for the managed boot queue. Other simulated/identity
	// clients do not own the platform-wide VT-d transition.
	bool (*beginReturn)(void*,const BcsReturn&)=nullptr;
	bool (*returnHeld)(void*,uint64_t)=nullptr;
	bool valid() const {
		return acquireFn && epochFn && verifyFn && policyFn && releaseFn
			&& mapping.hold && mapping.mapPinnedPage && mapping.drop && mapping.stillUsable
			&& cachePolicyFn && cacheQuiesceFn && cacheQuiescedFn && cacheResumeFn && enterFn && leaveFn;
	}
	DmaLeaseResult acquire() const { return valid()?acquireFn(cookie):DmaLeaseResult::Unsupported; }
	uint64_t epoch() const { return valid()?epochFn(cookie):0; }
	bool verify(uint64_t e) const { return valid() && verifyFn(cookie,e); }
	CopyMemoryPolicy policy(uint64_t e) const { return valid()?policyFn(cookie,e):CopyMemoryPolicy{}; }
	bool release() const { return !valid() || releaseFn(cookie); }
	int32_t nativeStatus() const { return nativeStatusFn ? nativeStatusFn(cookie) : 0; }
	void reportFailure(uint32_t stage,uint32_t failure,int32_t status) const {
		if (failureStatusFn) failureStatusFn(cookie,stage,failure,status);
	}
	void reportCachePolicy(uint64_t epoch,const CachePolicyDiagnostic& evidence) const {
		if (cachePolicyFn) cachePolicyFn(cookie,epoch,evidence);
	}
	bool cacheQuiesce() const { return valid() && cacheQuiesceFn(cookie); }
	bool cacheQuiesced() const { return valid() && cacheQuiescedFn(cookie); }
	bool cacheResume() const { return valid() && cacheResumeFn(cookie); }
	bool enter(uint64_t e,bool recovery) const {
		return valid() && enterFn(cookie,e,recovery);
	}
	bool leave(uint64_t e,bool recovery) const {
		return valid() && leaveFn(cookie,e,recovery);
	}
	template<class Cleanup> int32_t failStart(uint32_t stage,uint32_t failure,
		int32_t nativeStatus,int32_t busyStatus,Cleanup cleanup) const {
		reportFailure(stage,failure,nativeStatus);
		return cleanup()==0 ? nativeStatus : busyStatus;
	}
	void reportCleanup(int32_t status) const {
		if (cleanupStatusFn) cleanupStatusFn(cookie,status);
	}
};
template<class T> DmaSession dmaSession(T& owner)
{
	return {&owner,
		[](void* p){return static_cast<T*>(p)->acquire();},
		[](void* p){return static_cast<T*>(p)->epoch();},
		[](void* p,uint64_t e){return static_cast<T*>(p)->verify(e);},
		[](void* p,uint64_t e){return static_cast<T*>(p)->policy(e);},
		[](void* p){return static_cast<T*>(p)->release();},owner.callbacks(),
		[](void* p){return static_cast<T*>(p)->nativeStatus();},
		[](void* p,int32_t status){static_cast<T*>(p)->reportCleanup(status);},
		[](void* p,uint32_t stage,uint32_t failure,int32_t status) {
			static_cast<T*>(p)->reportFailure(stage,failure,status);
		},
		[](void* p,uint64_t epoch,const CachePolicyDiagnostic& evidence) {
			static_cast<T*>(p)->reportCachePolicy(epoch,evidence);
		},
		[](void* p){return static_cast<T*>(p)->parkForCachePolicy();},
		[](void* p){return static_cast<T*>(p)->cachePolicyParked();},
		[](void* p){return static_cast<T*>(p)->unparkAfterCachePolicy();},
		[](void* p,uint64_t e,bool recovery){return static_cast<T*>(p)->enter(e,recovery);},
		[](void* p,uint64_t e,bool recovery){return static_cast<T*>(p)->leave(e,recovery);}};
}
}
#endif
