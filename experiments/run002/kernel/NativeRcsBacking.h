// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_BACKING_H
#define RENKU_RUN002_NATIVE_RCS_BACKING_H
#include "MapPinnedPages.h"
#include "PinnedRcsMemory.h"
#include "NativeCache.h"
#include "BcsCsb.h"

namespace n150_copy {
// One lifetime, one VT-d seal shared with the desktop. Mapping is legal
// only while the parent is extending its unpublished image. The first
// page is the engine status page, independent of the context ppHWSP.
class NativeRcsBacking {
public:
	NativeRcsBacking()=default;
	NativeRcsBacking(const NativeRcsBacking&)=delete;
	NativeRcsBacking& operator=(const NativeRcsBacking&)=delete;
	static constexpr unsigned pages=1+kRcsVmPages+kRcsGlobalPages;
	static_assert(pages==34 && B_PAGE_SIZE==kGpuPage);

	status_t reserve(uint64_t epoch,DmaOwner owner,CopyMemoryPolicy policy) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fArea>=0 || fEpoch) return B_BUSY;
		if (!epoch || !owner.cookie || !owner.mapPinnedPageAccess || !owner.seal
			|| !owner.stillUsable || !validCopyMemoryPolicy(policy)) return B_BAD_VALUE;
		fEpoch=epoch;
		fRoute=owner;
		fPolicy=policy;
		void* cpu=nullptr;
		fArea=create_area("N150 desktop RCS",&cpu,B_ANY_KERNEL_ADDRESS,pages*kGpuPage,
			B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if (fArea<0) return fArea;
		fBase=static_cast<uint64_t*>(cpu);
		// Record addresses inside the *parent* mapping transaction. A
		// partial append requires abandoning the whole unpublished plan.
		const DmaOwner capture{this,nullptr,deny,nullptr,nullptr,nullptr,
			[](void* p,uint64_t pa,uint64_t& va,bool wr) {
				auto& b=self(p);
				va=0;
				if (b.fCount>=pages || wr!=writable(b.fCount)
					|| !b.fRoute.mapPinnedPageAccess(b.fRoute.cookie,pa,va,wr)
					|| va==pa || !validDmaPage(va)) return false;
				b.fPhysical[b.fCount++]=pa;
				return true;
			}};
		if (!mapPinnedPages(fBase,pages,capture,policy,fBus,writable)
			|| fCount!=pages) return B_BAD_DATA;
		__builtin_memset(fBase,0,pages*kGpuPage);
		fReady=true;
		return B_OK;
	}
	// The parent calls releasable BEFORE any VT-d restoration, then
	// discard ONLY after proving the old root and GGTT were restored.
	bool releasable() const { return !fBusy && !fActive && !fBorrowed; }
	status_t discard() {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fActive || fBorrowed) return B_BUSY;
		fReady=false;
		if (fArea>=0 && delete_area(fArea)!=B_OK) return B_BUSY;
		fArea=-1;
		fBase=nullptr;
		return B_OK;
	}
private:
	friend class NativeRcsDesktop;
	static NativeRcsBacking& self(void* p) { return *static_cast<NativeRcsBacking*>(p); }
	static bool deny(void*,uint64_t,uint64_t& va) { va=0; return false; }
	static bool writable(unsigned i) {
		return !i || i==kRcsTargetPage+1 || i==kRcsReceiptPage+1 || i>kRcsVmPages+1;
	}
	bool live() const {
		return fActive && fReady && fRoute.stillUsable(fRoute.cookie);
	}
	bool acquire(uint64_t epoch) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fActive || fBorrowed || !fReady || fEpoch!=epoch
			|| !fRoute.stillUsable(fRoute.cookie)) return false;
		fActive=true;
		return true;
	}
	bool refresh() {
		const DmaPage hwsp{fBase,fBus[0]};
		return live() && syncPinnedCpuPages(&hwsp,1) && live();
	}
	bool seed() {
		if (!live() || fBorrowed) return false;
		const auto initial=[](unsigned i) {
			return i>=kCsbRingOffset/8 && i<kCsbRingOffset/8+kCsbEntries ? UINT64_MAX:0;
		};
		for (unsigned i=0;i<512;++i) fBase[i]=initial(i);
		if (!refresh()) return false;
		const volatile uint64_t* words=fBase;
		for (unsigned i=0;i<512;++i) if (words[i]!=initial(i)) return false;
		return true;
	}
	// PinnedRcsMemory repeats get_memory_map on this exact allocation.
	// Match each physical address and permission against the immutable
	// mapping. Do not call hold/map/seal/drop on an already active route.
	DmaOwner borrow() {
		return {this,[](void* p) {
				auto& b=self(p);
				if (b.fBorrowed || !b.live()) return false;
				b.fNext=1;
				b.fBorrowed=true;
				return true;
			},deny,[](void* p) {
				auto& b=self(p);
				if (!b.fActive || !b.fBorrowed) return false;
				b.fBorrowed=false;
				b.fNext=0;
				return true;
			},[](void* p) {
				auto& b=self(p);
				return b.fBorrowed && b.fNext==pages+1 && b.live();
			},[](void* p) {
				auto& b=self(p);
				if (!b.fBorrowed || b.fNext!=pages || !b.live()) return false;
				++b.fNext;
				return true;
			},[](void* p,uint64_t pa,uint64_t& va,bool wr) {
				auto& b=self(p);
				va=0;
				const auto i=b.fNext;
				if (!b.fBorrowed || !i || i>=pages || wr!=writable(i)
					|| pa!=b.fPhysical[i] || !b.live()) return false;
				va=b.fBus[b.fNext++];
				return true;
			}};
	}
	DmaOwner fRoute{};
	CopyMemoryPolicy fPolicy{};
	uint64_t fEpoch=0,fPhysical[pages]{},fBus[pages]{};
	uint64_t* fBase=nullptr;
	area_id fArea=-1;
	unsigned fNext=0,fCount=0;
	bool fBusy=false,fReady=false,fActive=false,fBorrowed=false;
};
}
#endif
