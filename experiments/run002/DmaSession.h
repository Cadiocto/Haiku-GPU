// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_DMA_SESSION_H
#define RENKU_RUN002_DMA_SESSION_H
#include "PinnedCopyMemory.h"
namespace n150_copy {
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
	bool valid() const {
		return acquireFn && epochFn && verifyFn && policyFn && releaseFn
			&& mapping.hold && mapping.mapPinnedPage && mapping.drop && mapping.stillUsable;
	}
	DmaLeaseResult acquire() const { return valid()?acquireFn(cookie):DmaLeaseResult::Unsupported; }
	uint64_t epoch() const { return valid()?epochFn(cookie):0; }
	bool verify(uint64_t e) const { return valid() && verifyFn(cookie,e); }
	CopyMemoryPolicy policy(uint64_t e) const { return valid()?policyFn(cookie,e):CopyMemoryPolicy{}; }
	bool release() const { return !valid() || releaseFn(cookie); }
};
template<class T> DmaSession dmaSession(T& owner)
{
	return {&owner,
		[](void* p){return static_cast<T*>(p)->acquire();},
		[](void* p){return static_cast<T*>(p)->epoch();},
		[](void* p,uint64_t e){return static_cast<T*>(p)->verify(e);},
		[](void* p,uint64_t e){return static_cast<T*>(p)->policy(e);},
		[](void* p){return static_cast<T*>(p)->release();},owner.callbacks()};
}
}
#endif
