// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_BACKING_H
#define RENKU_RUN002_NATIVE_VCS_BACKING_H
#include <KernelExport.h>
#include "PinnedCopyMemory.h"
#include "NativeVcsContext.h"
#include "NativeHcpStorage.h"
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

	// An explicit pool is a pre-seal budget, never a request to grow a
	// published mapping. Keep the existing single 4K reservation even if
	// a smaller resolution is requested for multiple destinations.
	// Exclusive HCP reuses the same physical allocation, never at the
	// same time as AVC. Sizes are kernel-only pre-seal upper bounds.
	// AVC targets are physical slots. HCP has at most two short-term
	// references and one write destination, independently of VA IDs.
	static constexpr unsigned hcpSlots=3,hcpSpans=18;
	struct HcpBudget { unsigned tables,picture,mv,scratch,width,height; };
	struct Pool {
		unsigned width,height,targets;
		bool lowDelay=false;
		HcpBudget hcp{};
	};
	using VerifyHcp=bool (*)(void*,uint64_t,uint64_t,uint64_t,unsigned);
	static constexpr Pool desktopPool(bool workers)
	{
		return {1920,1088,workers ? 20u:2u,true};
	}
	static bool planHcp(unsigned w,unsigned h,HcpBudget& out)
	{
		HevcStorage s{};
		if (w>AvcMfx::maxWidth || h>AvcMfx::maxHeight || !HevcStorage::plan(w,h,10,6,s))
			return false;
		const auto page=[](unsigned n) { return (n+4095)&~4095u; };
		const auto bytes=[&](const HevcStorage::Store& t) {
			return page(t.line)+page(t.tileLine)+page(t.tileColumn);
		};
		const unsigned scratch=bytes(s.deblock)+bytes(s.metadata)+bytes(s.sao);
		const unsigned y=page(s.surfaceBytes),mv=page(s.mvBytes);
		// 18 guarded mappings plus Batch, NAL prefetch and Stamp pages.
		const unsigned end=0x201000+(hcpSpans+3)*4096+L::maxNal+scratch+hcpSlots*(y+mv);
		out={(7+((end-1)>>21))*4096,y,mv,scratch,w,h};
		return true;
	}
	// A single owner borrows either AVC or HCP at any moment. Reserve
	// the maximum of each resource, never the product of UHD and 20 IDs.
	// The cold desktop keeps its previous two-slot, AVC-only budget.
	static bool desktopPlan(bool workers,Pool& out)
	{
		auto pool=desktopPool(workers);
		if (workers && !planHcp(3840,2160,pool.hcp)) return false;
		out=pool;
		return true;
	}
	status_t extend(const Domain& d,Maps& pending,unsigned pat)
	{
		return extend(d,pending,pat,{AvcMfx::maxWidth,AvcMfx::maxHeight,1});
	}
	status_t extend(const Domain& d,Maps& pending,unsigned pat,const Pool& pool)
	{
		using namespace n150_copy;
		if (fBusy || fDomain.epoch) return B_BUSY;
		Guard lock(fBusy);
		if (!d.epoch || !d.cookie || !d.preparing || !d.online || !d.restored
			|| !d.prior || d.prior->count>VtdPredecessor::maximum
			|| !validDmaPage(d.root) || !validCopyMemoryPolicy(d.policy)
			|| d.policy.host.limit!=kVaLimit || d.policy.device.limit!=kVaLimit
			|| !vtdRange(d.boot,kVaLimit) || pat>3 || pending.count>Maps::kCapacity
			|| !d.preparing(d.cookie,d.epoch)) return B_BAD_VALUE;
		const auto existing=vtdSlTableCount(pending.maps,pending.count,39,d.walk);
		if (!existing) return B_BAD_VALUE;
		L capacity{},multiple{};
		if (!capacity.configure(AvcMfx::maxWidth,AvcMfx::maxHeight)
			|| !storage(pool,multiple)) return B_BAD_VALUE;
		for (unsigned i=0;i<L::Count;++i)
			if (multiple.bo[i].bytes>capacity.bo[i].bytes)
				capacity.bo[i].bytes=multiple.bo[i].bytes;
		const auto& h=pool.hcp;
		if (h.tables || h.picture || h.mv || h.scratch || h.width || h.height) {
			HcpBudget expected{};
			if (!pool.lowDelay || !planHcp(h.width,h.height,expected)
				|| h.tables!=expected.tables || h.picture!=expected.picture
				|| h.mv!=expected.mv || h.scratch!=expected.scratch)
				return B_BAD_VALUE;
			const auto enlarge=[&](unsigned id,unsigned bytes) {
				if (capacity.bo[id].bytes<bytes) capacity.bo[id].bytes=bytes;
			};
			enlarge(L::Tables,h.tables*hcpSlots);
			enlarge(L::Output,h.picture*hcpSlots);
			enlarge(L::Mv,h.mv*hcpSlots);
			enlarge(L::DummyMv,h.picture+h.mv);
			enlarge(L::Intra,h.scratch);
		}
		fPool=pool;
		fDomain=d;
		fMemory.pat=pat;
		fUnion=pending;
		uint64_t bytes=kGpuPage*(VcsGlobals::pages+2);
		for (const auto& bo:capacity.bo) bytes+=bo.bytes+kGpuPage;
		const uint64_t stride=(bytes+0x1fffff)&~UINT64_C(0x1fffff);
		// The range is 2 MiB aligned. Every occupied 2 MiB chunk needs
		// a distinct VT-d PT in addition to those of the existing plan.
		// Reject impossible budgets before pinning potentially large areas.
		const auto leaves=(bytes-kGpuPage+0x1fffff)>>21;
		if (leaves>kVtdSlMaxTables-existing || stride>kVaLimit/128
			|| Maps::kCapacity-pending.count<L::Count+2) return B_NO_MEMORY;
		for (unsigned i=1;i<=128;++i) {
			const Range r{kVaLimit-i*stride,stride};
			if (!available(r)) continue;
			// A new GiB group also requires its own page directory.
			auto need=existing+leaves;
			for (auto group=r.start>>30;group<=((r.start+bytes-kGpuPage-1)>>30);++group) {
				bool found=false;
				for (size_t j=0;j<fUnion.count && !found;++j) {
					const auto& m=fUnion.maps[j];
					found=vtdOverlap({group<<30,UINT64_C(1)<<30},
						{m.iova,m.pageCount*kGpuPage});
				}
				if (!found) ++need;
			}
			if (need<=kVtdSlMaxTables) { fGrant=r; break; }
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
		return borrowPool(e,l,1,out);
	}
	bool hasPool() const { return fReady && fPool.targets>1; }
	bool hasPredictionPool() const { return hasPool() && fPool.lowDelay; }
	bool predicting() const { return fBorrowed && fLowDelay && !fHcp; }
	bool hasHcpPool() const { return hasPredictionPool() && fPool.hcp.tables; }
	bool hcpPolicy(void* cookie,uint64_t epoch) const {
		return cookie && epoch && domain(cookie,epoch) && hasHcpPool()
			&& fMemory.pat==3 && !avp();
	}
	bool hcp() const { return fBorrowed && fHcp; }
	bool avp() const { return hcp() && fAvp; }
	bool verifyHcp(uint64_t e,uint64_t root,uint64_t serial,unsigned bytes) const
	{
		return hcp() && acceptsRoot(e,root) && fHcp(fHcpCookie,e,root,serial,bytes);
	}
	// Borrow immutable VT-d runs. Only table, output and MV are arrays.
	// All IDR dummy input is device-read-only. Scratch is partitioned
	// later from one RW span, with separate guarded GPU virtual ranges.
	status_t borrowHcp(uint64_t e,unsigned w,unsigned h,unsigned count,void* cookie,
		VerifyHcp verify,AvcMemory& out,bool avp=false)
	{
		if (fBusy || fBorrowed) return B_BUSY;
		Guard lock(fBusy);
		if (!live(e) || !cookie || !verify || !hasHcpPool() || count!=hcpSlots
			|| !w || !h || ((w|h)&7) || w>fPool.hcp.width || h>fPool.hcp.height)
			return B_NOT_ALLOWED;
		const auto& b=fPool.hcp;
		auto pool=fMemory;
		pool.object[L::Tables].bytes=b.tables*count;
		pool.object[L::Output].bytes=b.picture*count;
		pool.object[L::Mv].bytes=b.mv*count;
		pool.object[L::DummyMv].bytes=b.picture+b.mv;
		pool.object[L::Intra].bytes=b.scratch;
		for (unsigned i=0;i<L::Count;++i) {
			const auto& a=pool.object[i];
			if (a.bytes>fMemory.object[i].bytes || !pinned(a,0,a.bytes)) return B_BAD_DATA;
		}
		if (!live(e)) return B_NOT_ALLOWED;
		out=fCurrent=pool;
		fTargets=count;
		fLowDelay=true;
		fHcp=verify;
		fAvp=avp;
		fHcpCookie=cookie;
		fBorrowed=true;
		return B_OK;
	}
	// The copy destination is a separate kernel allocation, never any
	// slot, inactive padding, LRCA, ring, status or workaround page.
	bool separateHcpCopy(uint64_t e,const uint8_t* dst,size_t n) const
	{
		if (!hcp() || !held(e,&fCurrent) || !dst || !n || uintptr_t(dst)>UINTPTR_MAX-n)
			return false;
		const auto overlaps=[&](const auto& a) {
			return uintptr_t(dst)<uintptr_t(a.cpu)+a.bytes && uintptr_t(a.cpu)<uintptr_t(dst)+n;
		};
		for (const auto& a:fMemory.object) if (overlaps(a)) return false;
		return !overlaps(fGlobal);
	}
	bool hcpPinned(uint64_t e,unsigned id,unsigned offset,unsigned bytes) const
	{
		return hcp() && id<L::Count && held(e,&fCurrent)
			&& pinned(fCurrent.object[id],offset,bytes);
	}
	status_t borrowPool(uint64_t e,const L& l,unsigned targets,AvcMemory& out)
	{
		if (fBusy || fBorrowed) return B_BUSY;
		Guard lock(fBusy);
		L actual{};
		if (!live(e) || !storage({l.width,l.height,targets,l.lowDelay},actual)) return B_NOT_ALLOWED;
		if ((l.lowDelay && !hasPredictionPool()) || targets>fPool.targets || (targets>1
			&& (l.width>fPool.width || l.height>fPool.height))) return B_NOT_SUPPORTED;
		AvcMemory image=fMemory;
		for (unsigned i=0;i<L::Count;++i) {
			auto& m=image.object[i];
			if (actual.bo[i].bytes>m.bytes) return B_BAD_VALUE;
			m.bytes=actual.bo[i].bytes;
			// Compare every active page against its original pre-seal pin.
			if (!pinned(m,0,m.bytes)) return B_BAD_DATA;
		}
		if (!image.valid(actual) || !live(e)) return B_NOT_ALLOWED;
		fCurrent=image;
		fLowDelay=l.lowDelay;
		fTargets=targets;
		out=image;
		fBorrowed=true;
		return B_OK;
	}
	// Only exact roots in the borrowed prefix can address this queue.
	// PPGTT roots are IOVAs in the same immutable VT-d domain. Never
	// use an interior page of a tree or a stale, unborrowed slot.
	bool acceptsRoot(uint64_t e,uint64_t root) const
	{
		if (!fBorrowed || !fTargets || !held(e,&fCurrent)) return false;
		const auto& a=fCurrent.object[L::Tables];
		return root>=a.iova && root-a.iova<a.bytes && !((root-a.iova)%(a.bytes/fTargets));
	}
	// Only a detached reusable queue may borrow a read-only reference.
	// Recheck both pictures' original pins and the exact mapping selected
	// by the immediately preceding root. Zero means an IDR (scratch only).
	bool references(uint64_t e,const L& layout,uint64_t root,uint64_t previous) const
	{
		if (!predicting() || !acceptsRoot(e,root)
			|| (previous && !acceptsRoot(e,previous))) return false;
		const auto& a=fCurrent.object[L::Tables];
		const auto slot=[&](uint64_t at) { return unsigned((at-a.iova)/(a.bytes/fTargets)); };
		const auto dst=slot(root),src=previous ? slot(previous):fTargets;
		if (dst==src || !stillPinned(L::Tables,dst) || !stillPinned(L::Output,dst)
			|| !stillPinned(L::Mv,dst) || (previous
				&& (!stillPinned(L::Output,src) || !stillPinned(L::Mv,src)))) return false;
		return avcReferenceMap(layout,fCurrent,fTargets,dst,src,true) && held(e,&fCurrent);
	}
	// The six GGTT slots remain shared and require separate proof of
	// eviction before reuse. Ring is read-only, HWSP and LRCA writable.
	bool globals(uint64_t e,uint64_t root,uint32_t base,VcsGlobals& out) const
	{
		if (!acceptsRoot(e,root)) return false;
		if (fTargets>1) {
			const auto& a=fCurrent.object[L::Tables];
			const unsigned slot=unsigned((root-a.iova)/(a.bytes/fTargets));
			if (!stillPinned(L::Tables,slot) || !stillPinned(L::Output,slot)
				|| (fLowDelay && !stillPinned(L::Mv,slot))) return false;
		}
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
		fHcp=nullptr;
		fAvp=false;
		fHcpCookie=nullptr;
		fTargets=0;
		fLowDelay=false;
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
	static bool storage(const Pool& pool,L& l)
	{
		const auto n=pool.targets;
		if (!n || n>RENKU_VLD_MAX_TARGETS || (pool.lowDelay && n<2)
			|| !l.configure(pool.width,pool.height,pool.lowDelay) || l.bo[L::Mv].bytes>UINT32_MAX/n
			|| l.bo[L::Tables].bytes>UINT32_MAX/n || l.bo[L::Output].bytes>UINT32_MAX/n)
			return false;
		l.bo[L::Tables].bytes*=n;
		l.bo[L::Output].bytes*=n;
		if (pool.lowDelay) l.bo[L::Mv].bytes*=n;
		return true;
	}
	bool stillPinned(unsigned id,unsigned slot) const
	{
		const auto& a=fCurrent.object[id];
		const unsigned bytes=a.bytes/fTargets;
		return pinned(a,slot*bytes,bytes);
	}
	bool pinned(const AvcMemory::Lease& a,unsigned offset,unsigned bytes) const
	{
		if (!a.cpu || !bytes || (offset|bytes)%4096 || offset>a.bytes || bytes>a.bytes-offset
			|| a.iova>=n150_copy::kVaLimit || a.bytes>n150_copy::kVaLimit-a.iova
			|| fUnion.count>Maps::kCapacity) return false;
		// vtdSlTableCount certified strict IOVA ordering and physical run
		// lengths before sealing. Query the VM again on every call. Haiku
		// vm.cpp __get_memory_map_haiku with one entry walks every page,
		// rejects a discontinuity and returns the full extent on success.
		// Stop at the next run or permission boundary. Limit the duration
		// of each VM lock and never retry a short or failed translation.
		constexpr unsigned limit=128*4096;
		for (size_t i=0;bytes && i<fUnion.count;++i) {
			const auto& m=fUnion.maps[i];
			const auto va=a.iova+offset;
			if (va<m.iova) return false;
			const auto delta=va-m.iova;
			const uint64_t span=uint64_t(m.pageCount)*4096;
			if (delta>=span) continue;
			if (m.access!=(a.writable ? Access::ReadWrite:Access::Read)) return false;
			unsigned left=span-delta<bytes ? unsigned(span-delta):bytes;
			while (left) {
				const unsigned n=left>limit ? limit:left;
				physical_entry actual{};
				if (get_memory_map(a.cpu+offset,n,&actual,1)!=B_OK || actual.size!=n
					|| actual.address!=m.physical+(a.iova+offset-m.iova)) return false;
				offset+=n;
				bytes-=n;
				left-=n;
			}
		}
		return !bytes;
	}
	bool live(uint64_t e) const
	{
		return fReady && e==fDomain.epoch && fDomain.online(fDomain.cookie,e);
	}
	bool available(Range r) const
	{
		using namespace n150_copy;
		if (vtdOverlap(r,fDomain.boot) || intersectsDmaPage(fDomain.root,r)) return false;
		for (size_t i=0;i<fDomain.prior->count;++i)
			if (intersectsDmaPage(fDomain.prior->pages[i].physical,r)) return false;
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
	VerifyHcp fHcp=nullptr;
	void* fHcpCookie=nullptr;
	Domain fDomain{};
	Pool fPool{};
	unsigned fTargets=0;
	Maps fUnion{};
	Range fGrant{};
	AvcMemory fMemory{},fCurrent{};
	AvcMemory::Lease fGlobal{};
	area_id fArea[L::Count+1]{};
	unsigned fCount=0;
	bool fBusy=false,fReady=false,fBorrowed=false,fLowDelay=false,fAvp=false;
};
}
#endif
