// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_BACKING_H
#define RENKU_RUN002_NATIVE_VCS_BACKING_H
#include <KernelExport.h>
#include "PinnedCopyMemory.h"
#include "NativeVcsContext.h"
#include "NativeCache.h"
#include "VtdMapPlan.h"
#include "VtdPredecessor.h"

namespace n150_media {

// Kernel-private storage owned by the retained display domain. Extend the
// *unpublished* union once. Never modify a live VT-d image or install a
// second root. Allocate this non-copyable object off the kernel stack.
class NativeVcsBacking {
	using L=AvcLayout;
	using Maps=n150_copy::VtdMapPlan;
	using Range=n150_copy::DmaRange;
	using Map=n150_copy::VtdSlMap;
	using Access=n150_copy::VtdAccess;
	struct Guard {
		bool& busy;
		explicit Guard(bool& b) : busy(b) { busy=true; }
		~Guard() { busy=false; }
	};
public:
	// Serialized by the parent. preparing means unpublished; online also
	// proves the platform lease and *this exact* immutable union. restored
	// means no VCS execution, active GGTT grant or translated mapping remains.
	struct Domain {
		void* cookie;
		uint64_t epoch,root;
		n150_copy::VtdAw walk;
		n150_copy::CopyMemoryPolicy policy;
		const n150_copy::VtdPredecessor* prior;
		Range boot;
		bool (*preparing)(void*,uint64_t);
		bool (*online)(void*,uint64_t);
		bool (*restored)(void*,uint64_t);
	};
	NativeVcsBacking()=default;
	NativeVcsBacking(const NativeVcsBacking&)=delete;
	NativeVcsBacking& operator=(const NativeVcsBacking&)=delete;

	status_t extend(const Domain& d,Maps& pending,unsigned pat)
	{
		using namespace n150_copy;
		if (fBusy || fDomain.epoch) return B_BUSY;
		Guard lock(fBusy);
		if (!d.epoch || !d.cookie || !d.preparing || !d.online || !d.restored
			|| !d.prior || d.prior->count>VtdPredecessor::maximum
			|| !validDmaPage(d.root) || !validCopyMemoryPolicy(d.policy)
			|| d.policy.host.limit!=kVaLimit || d.policy.device.limit!=kVaLimit
			|| !vtdRange(d.boot,kVaLimit) || pat>3 || pending.count>Maps::kCapacity
			|| !vtdSlTableCount(pending.maps,pending.count,39,d.walk)
			|| !d.preparing(d.cookie,d.epoch)) return B_BAD_VALUE;
		L capacity{};
		if (!capacity.configure(AvcMfx::maxWidth,AvcMfx::maxHeight)) return B_BAD_VALUE;
		fDomain=d;
		fMemory.pat=pat;
		fUnion=pending;
		uint64_t bytes=kGpuPage*(VcsGlobals::pages+2);
		for (const auto& bo:capacity.bo) bytes+=bo.bytes+kGpuPage;
		const uint64_t stride=(bytes+0x1fffff)&~UINT64_C(0x1fffff);
		for (unsigned i=1;i<=128;++i) {
			const Range r{kVaLimit-i*stride,stride};
			if (available(r)) { fGrant=r; break; }
		}
		if (!fGrant.bytes) return B_NO_MEMORY;
		uint64_t next=fGrant.start+kGpuPage;
		for (unsigned i=0;i<=L::Count;++i) {
			if (!d.preparing(d.cookie,d.epoch)) return B_NOT_ALLOWED;
			const bool globals=i==L::Count;
			const auto bo=globals ? L::Span{0,VcsGlobals::pages*4096,true}:capacity.bo[i];
			void* cpu=nullptr;
			const auto id=create_area("N150 VCS private",&cpu,B_ANY_KERNEL_ADDRESS,
				bo.bytes,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
			if (id<0) return id;
			fArea[fCount++]=id;
			if (!cpu || (uintptr_t(cpu)&4095) || uintptr_t(cpu)>UINTPTR_MAX-bo.bytes)
				return B_BAD_DATA;
			auto& a=globals ? fGlobal:fMemory.object[i];
			a={static_cast<uint8_t*>(cpu),next,bo.bytes,bo.writable};
			for (unsigned offset=0;offset<a.bytes;offset+=4096) {
				physical_entry entry{};
				if (get_memory_map(a.cpu+offset,4096,&entry,1)!=B_OK
					|| entry.size!=4096 || !validDmaPage(entry.address)
					|| entry.address==d.root || d.prior->contains(entry.address)
					|| intersectsDmaPage(entry.address,d.boot)
					|| intersectsDmaPage(entry.address,fGrant)) return B_BAD_DATA;
				for (size_t j=0;j<d.policy.host.count;++j)
					if (intersectsDmaPage(entry.address,d.policy.host.ranges[j]))
						return B_NOT_ALLOWED;
				if (!append(next+offset,entry.address,a.writable && (!globals || offset))) return B_BAD_DATA;
			}
			next+=a.bytes+kGpuPage;
		}
		if (!fMemory.valid(capacity) || !vtdSlTableCount(fUnion.maps,fUnion.count,39,d.walk)
			|| !d.preparing(d.cookie,d.epoch)) return B_BAD_DATA;
		// All ranges accepted. No partial plan can reach the parent on error.
		for (const auto& a:fMemory.object) {
			const auto p=uintptr_t(a.cpu),q=uintptr_t(fGlobal.cpu);
			if (p<q+fGlobal.bytes && q<p+a.bytes) return B_BAD_DATA;
		}
		for (const auto& a:fMemory.object) memset(a.cpu,0,a.bytes);
		memset(fGlobal.cpu,0,fGlobal.bytes);
		if (!d.preparing(d.cookie,d.epoch)) return B_NOT_ALLOWED;
		pending=fUnion;
		fReady=true;
		return B_OK;
	}
	// The engine owner must independently prove detached VCS context and
	// exclusive custody before borrowing, then again before giveBack.
	status_t borrow(uint64_t e,const L& l,AvcMemory& out)
	{
		if (fBusy || fBorrowed) return B_BUSY;
		Guard lock(fBusy);
		L actual{};
		if (!live(e) || !actual.configure(l.width,l.height)) return B_NOT_ALLOWED;
		AvcMemory image=fMemory;
		for (unsigned i=0;i<L::Count;++i) {
			auto& m=image.object[i];
			if (actual.bo[i].bytes>m.bytes) return B_BAD_VALUE;
			m.bytes=actual.bo[i].bytes;
			// Compare every active page against its original pre-seal pin.
			for (unsigned off=0;off<m.bytes;off+=4096) {
				physical_entry p{};
				if (get_memory_map(m.cpu+off,4096,&p,1)!=B_OK || p.size!=4096
					|| !matches(m.iova+off,p.address,m.writable)) return B_BAD_DATA;
			}
		}
		if (!image.valid(actual) || !live(e)) return B_NOT_ALLOWED;
		fCurrent=image;
		out=image;
		fBorrowed=true;
		return B_OK;
	}
	// Only the matching private VCS root can request the separate
	// six-slot GGTT image. Ring is read-only, HWSP and LRCA writable.
	bool globals(uint64_t e,uint64_t root,uint32_t base,VcsGlobals& out) const
	{
		if (!fBorrowed || !held(e,&fCurrent) || root!=fCurrent.object[L::Tables].iova)
			return false;
		VcsGlobals g{reinterpret_cast<uint32_t*>(fGlobal.cpu),fGlobal.iova,base};
		if (!g.valid()) return false;
		for (unsigned off=0;off<fGlobal.bytes;off+=4096) {
			physical_entry p{};
			if (get_memory_map(fGlobal.cpu+off,4096,&p,1)!=B_OK || p.size!=4096
				|| !matches(g.iova+off,p.address,off!=0)) return false;
		}
		if (!held(e,&fCurrent)) return false;
		out=g;
		return true;
	}
	// Also required on close without a user WAIT. A CSB tagged by the
	// ring alone cannot prove execution of the intended PPGTT batch.
	bool stamped(uint64_t e,uint64_t serial) const
	{
		if (!serial || !held(e,&fCurrent)) return false;
		const auto& a=fCurrent.object[L::Stamp];
		physical_entry page{};
		if (!a.cpu || a.bytes!=4096 || !a.writable
			|| get_memory_map(a.cpu,4096,&page,1)!=B_OK || page.size!=4096
			|| !matches(a.iova,page.address,true)
			|| !n150_copy::syncPinnedVtdTables(a.cpu,1)) return false;
		return *reinterpret_cast<const volatile uint64_t*>(a.cpu)==serial && held(e,&fCurrent);
	}
	bool held(uint64_t e,const AvcMemory* mem) const
	{
		if (fBusy || !live(e)) return false;
		if (!mem) return true;
		if (!fBorrowed || fCurrent.pat!=mem->pat) return false;
		for (unsigned i=0;i<L::Count;++i) {
			const auto& a=fCurrent.object[i];
			const auto& b=mem->object[i];
			if (a.cpu!=b.cpu || a.iova!=b.iova || a.bytes!=b.bytes
				|| a.writable!=b.writable) return false;
		}
		return true;
	}
	status_t giveBack(uint64_t e,bool (*evicted)(void*,uint64_t),void* queue=nullptr)
	{
		if (fBusy || !fBorrowed || e!=fDomain.epoch || !evicted) return B_NOT_ALLOWED;
		Guard lock(fBusy);
		if (!evicted(queue ? queue:fDomain.cookie,e)) return B_BUSY;
		memset(fGlobal.cpu,0,fGlobal.bytes);
		for (const auto& a:fCurrent.object) memset(a.cpu,0,a.bytes);
		fCurrent={};
		fBorrowed=false;
		return B_OK;
	}
	bool domain(void* cookie,uint64_t e) const { return cookie==fDomain.cookie && e==fDomain.epoch; }
	// Includes all unmapped holes. Adjacent owners must exclude the
	// entire reserved interval, not just its translated leaves.
	n150_copy::DmaRange reservedRange() const { return fGrant; }
	bool releasable() const { return !fBorrowed && !fBusy; }
	status_t discard()
	{
		if (!releasable()) return B_BUSY;
		Guard lock(fBusy);
		if (fCount && !fDomain.restored(fDomain.cookie,fDomain.epoch)) return B_BUSY;
		fReady=false;
		while (fCount) {
			if (delete_area(fArea[fCount-1])!=B_OK) return B_BUSY;
			--fCount;
		}
		return B_OK;
	}
private:
	bool live(uint64_t e) const
	{
		return fReady && e==fDomain.epoch && fDomain.online(fDomain.cookie,e);
	}
	bool available(Range r) const
	{
		using namespace n150_copy;
		if (vtdOverlap(r,fDomain.boot) || intersectsDmaPage(fDomain.root,r)) return false;
		const AddressRestrictions* policies[]={&fDomain.policy.host,&fDomain.policy.device};
		for (const auto* p:policies)
			for (size_t i=0;i<p->count;++i)
				if (vtdOverlap(r,p->ranges[i])) return false;
		for (size_t i=0;i<fUnion.count;++i) {
			const auto& m=fUnion.maps[i];
			const uint64_t bytes=m.pageCount*kGpuPage;
			if (vtdOverlap(r,{m.iova,bytes}) || vtdOverlap(r,{m.physical,bytes})) return false;
		}
		return true;
	}
	bool append(uint64_t va,uint64_t pa,bool writable)
	{
		using namespace n150_copy;
		const auto access=writable ? Access::ReadWrite:Access::Read;
		size_t pos=0;
		for (size_t i=0;i<fUnion.count;++i) {
			const auto& m=fUnion.maps[i];
			if (vtdSlContainsPage(m,pa) || intersectsDmaPage(pa,{m.iova,m.pageCount*kGpuPage}))
				return false;
			pos+=m.iova<va;
		}
		if (pos) {
			auto& prev=fUnion.maps[pos-1];
			const uint64_t n=prev.pageCount*kGpuPage;
			if (prev.iova+n==va && prev.physical+n==pa && prev.access==access) {
				++prev.pageCount;
				return true;
			}
		}
		if (fUnion.count==Maps::kCapacity) return false;
		for (size_t i=fUnion.count;i>pos;--i) fUnion.maps[i]=fUnion.maps[i-1];
		fUnion.maps[pos]=Map{va,pa,access,1};
		++fUnion.count;
		return true;
	}
	bool matches(uint64_t va,uint64_t pa,bool writable) const
	{
		for (size_t i=0;i<fUnion.count;++i) {
			const auto& m=fUnion.maps[i];
			if (va>=m.iova && va-m.iova<uint64_t(m.pageCount)*4096)
				return m.physical+(va-m.iova)==pa
					&& m.access==(writable ? Access::ReadWrite:Access::Read);
		}
		return false;
	}
	Domain fDomain{};
	Maps fUnion{};
	Range fGrant{};
	AvcMemory fMemory{},fCurrent{};
	AvcMemory::Lease fGlobal{};
	area_id fArea[L::Count+1]{};
	unsigned fCount=0;
	bool fBusy=false,fReady=false,fBorrowed=false;
};
}
#endif
