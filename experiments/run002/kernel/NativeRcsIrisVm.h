// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_VM_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_VM_H
#include "NativeRcsProvider.h"
#include "LargeBlt.h"

namespace n150_copy {
// Private, already pinned contiguous IOVA spans (physical pages may be
// fragmented). The owner holds the *same* VT-d seal for tables, read-only
// BO snapshots and writable BO snapshots until all GPU users have left.
// No CPU GEM clone belongs to these spans. They must be exclusive, never
// borrowed from the active BCS framebuffer or an existing GGTT window.
struct RcsIrisPool {
	FrameSpan tables,inputs,outputs;
	const DmaRange* denied;
	size_t count;
	unsigned pat;
};

// One resident instance per submitting owner, off the kernel stack. This
// is the memory side only. A successful snapshot never grants permission
// to execute commands. Validate the private copies and every referenced
// resource, then synchronize the owner pages and recheck intact() before
// publishing any context. No caller-supplied GGTT or DMA address is used.
class NativeRcsIrisVm {
public:
	NativeRcsIrisVm()=default;
	NativeRcsIrisVm(const NativeRcsIrisVm&)=delete;
	NativeRcsIrisVm& operator=(const NativeRcsIrisVm&)=delete;
	using Job=rcs_file::Job;
	using Binding=rcs_file::Binding;
	using Ticket=rcs_file::Ticket;

	bool snapshot(const Job& job,const RcsIrisPool& pool) {
		if (fActive || fRevision==UINT64_MAX || !job.generation || !job.sequence || !job.context || !job.vm
			|| job.slot>1 || job.start || !job.bytes || job.bytes%8 || !job.objects
			|| !job.count || job.count>maxObjects
			|| job.generation<=fClosed
			|| (fClosed && !fDone.generation && job.sequence!=1)
			|| (fDone.generation && (fDone.generation!=job.generation || fDone.sequence>=job.sequence))
			|| overlap(uintptr_t(&job),sizeof(job),uintptr_t(this),sizeof(*this))
			|| overlap(uintptr_t(job.objects),job.count*sizeof(Binding),uintptr_t(this),sizeof(*this))
			|| !checkPool(pool)) return false;
		fTables=pool.tables;
		fInputs=pool.inputs;
		fOutputs=pool.outputs;
		fPat=pool.pat;
		fInputBytes=fOutputBytes=0;
		fDirs=fLeaves=0;
		fUsed=6; // root, PDP, scratch PDP/PD/PT, zero page
		for (unsigned i=0;i<job.count;++i) {
			const auto o=job.objects[i];
			const auto at=uintptr_t(o.storage);
			if (!o.handle || !at || !o.bytes || o.bytes>maxPayload
				|| at>UINTPTR_MAX-o.bytes || (o.bytes&4095) || !validDmaPage(o.gpuVa)
				|| o.gpuVa>kVaLimit-o.bytes || (!i && (o.writable || o.bytes<job.bytes))
				|| fInputBytes+fOutputBytes>maxPayload-o.bytes
				|| overlap(at,o.bytes,uintptr_t(this),sizeof(*this))) return false;
			const FrameSpan spans[]{pool.tables,pool.inputs,pool.outputs};
			for (const auto& s:spans)
				if (overlap(at,o.bytes,uintptr_t(s.cpu),s.device.bytes)) return false;
			for (unsigned j=0;j<i;++j) {
				const auto& prior=fCopies[j];
				if (o.handle==prior.handle || overlap(at,o.bytes,uintptr_t(fCpu[j]),prior.bytes)
					|| overlap(o.gpuVa,o.bytes,prior.gpuVa,prior.bytes)) return false;
			}
			const auto& span=o.writable ? pool.outputs:pool.inputs;
			auto& cursor=o.writable ? fOutputBytes:fInputBytes;
			if (o.bytes>span.device.bytes-cursor) return false;
			fCpu[i]=o.storage;
			fDma[i]=span.device.start+cursor;
			fCopies[i]={o.handle,o.bytes,o.gpuVa,o.writable,span.cpu+cursor/8};
			cursor+=o.bytes;
			for (auto key=o.gpuVa>>21;key<=((o.gpuVa+o.bytes-1)>>21);++key)
				if (!reserve(uint32_t(key))) return false;
		}
		// All ranges and table budgets were checked before the first
		// write into any DMA page. From here on use only private metadata.
		fExpanded=fChainedXor=false;
		fJob=job;
		fJob.objects=fCopies;
		for (unsigned i=0;i<fJob.count;++i)
			__builtin_memcpy(const_cast<void*>(fCopies[i].storage),fCpu[i],fCopies[i].bytes);
		++fRevision;
		fActive=true;
		return materialize(false);
	}
	bool expanded() const { return fActive && fExpanded; }
	bool chainedXor() const { return fActive && fChainedXor; }
	const Job* image() const { return fActive ? &fJob:nullptr; }
	uint64_t root() const { return fActive ? fTables.device.start:0; }
	unsigned tables() const { return fActive ? fUsed:0; }
	uint64_t inputs() const { return fActive ? fInputBytes:0; }
	uint64_t outputs() const { return fActive ? fOutputBytes:0; }
	bool intact() const { return fActive && materialize(true); }
	uint64_t revision() const { return fActive ? fRevision:0; }
	// Exclude every live GEM view and the full backing, including its
	// unused capacity, from the owner-supplied program comparison.
	bool independent(const void* ptr,size_t n) const {
		const auto at=uintptr_t(ptr);
		if (!fActive || !ptr || !n || at>UINTPTR_MAX-n
			|| overlap(at,n,uintptr_t(this),sizeof(*this))) return false;
		const FrameSpan spans[]{fTables,fInputs,fOutputs};
		for (const auto& s:spans)
			if (overlap(at,n,uintptr_t(s.cpu),s.device.bytes)) return false;
		for (unsigned i=0;i<fJob.count;++i)
			if (overlap(at,n,uintptr_t(fCpu[i]),fCopies[i].bytes)) return false;
		return true;
	}
	// The cold context and GGTT ring must not alias any part of the
	// leased spans, including unused capacity, file data or metadata.
	bool separateGlobal(const DmaPage& page) const {
		const uintptr_t cpu=uintptr_t(page.cpu);
		if (!fActive || !cpu || (cpu&4095) || cpu>UINTPTR_MAX-kGpuPage
			|| !validDmaPage(page.dma)
			|| overlap(cpu,kGpuPage,uintptr_t(this),sizeof(*this))) return false;
		const FrameSpan spans[]{fTables,fInputs,fOutputs};
		for (const auto& s:spans) {
			if (overlap(cpu,kGpuPage,uintptr_t(s.cpu),s.device.bytes)
				|| overlap(page.dma,kGpuPage,s.device.start,s.device.bytes)) return false;
		}
		for (unsigned i=0;i<fJob.count;++i)
			if (overlap(cpu,kGpuPage,uintptr_t(fCpu[i]),fCopies[i].bytes)) return false;
		return true;
	}

	// Strict lookups for the owner's command validator. Operand contents
	// are available before publication only, always from one private BO.
	// A writable snapshot cannot be used for indirect command fetches.
	const void* input(uint64_t va,uint64_t bytes) const {
		const auto* b=range(va,bytes,false);
		return b ? static_cast<const uint8_t*>(b->storage)+(va-b->gpuVa):nullptr;
	}
	bool writable(uint64_t va,uint64_t bytes) const { return range(va,bytes,true)!=nullptr; }
	// Before publication reserve the independent owner ticket. A lost
	// post cannot be cancelled by resetting a GEM name. Only a proven
	// completion and full unbind allow copying output back to the file.
	bool bind(const Ticket& ticket) {
		if (fTicket.cookie || !ticket.cookie || ticket.generation!=fJob.generation
			|| ticket.sequence!=fJob.sequence || !intact()) return false;
		fTicket=ticket;
		return true;
	}
	bool cancel() {
		if (!fActive || fTicket.cookie) return false;
		fActive=false;
		return true;
	}
	bool pending(const Ticket& t) const {
		return fTicket.cookie && fTicket.cookie==t.cookie && fTicket.sequence==t.sequence
			&& fTicket.generation==t.generation;
	}
	// The provider calls this after HWSP retirement, eviction and CPU
	// cache synchronization. File::progress releases the GEM handles
	// only after this provider returns Completed. No fence is inferred.
	bool restore(const Ticket& done) {
		if (!pending(done) || !intact()) return false;
		for (unsigned i=0;i<fJob.count;++i) {
			const auto& o=fCopies[i];
			if (o.writable) __builtin_memcpy(const_cast<void*>(fCpu[i]),o.storage,o.bytes);
		}
		fActive=false;
		fDone=done;
		fTicket={};
		return true;
	}
	// Only the owner may move a shared pool to a newer file serial,
	// after eviction and after scrubbing the full leased backing.
	bool lastCompleted(const Ticket& t) const {
		return !fActive && !fTicket.cookie && t.cookie && fDone.cookie==t.cookie
			&& fDone.generation==t.generation && fDone.sequence==t.sequence;
	}
	bool releaseGeneration(const Ticket& t) {
		if (!lastCompleted(t)) return false;
		fClosed=t.generation;
		fDone={};
		forget();
		return true;
	}
	static constexpr unsigned maxObjects=256,maxPayload=128u<<20;
	// Each allocation can straddle two adjacent PD and PT ranges
	// plus further 2 MiB ranges covered by full runs. At most 512 PDs.
	static constexpr unsigned maxDirs=512,maxLeaves=2*maxObjects+maxPayload/(2u<<20);
	static constexpr unsigned maxTables=6+maxDirs+maxLeaves;
private:
	// Drop stale CPU pointers after a complete scrub. A cancelled first
	// snapshot has no retirement ticket and cannot advance fClosed.
	void forget() {
		fJob={};
		fTables=fInputs=fOutputs={};
		for (auto& ptr:fCpu) ptr=nullptr;
		for (auto& o:fCopies) o={};
		for (auto& dma:fDma) dma=0;
		__builtin_memset(fPage,0,sizeof(fPage));
	}
	struct Slot { uint32_t key,index; };
	static bool overlap(uint64_t a,uint64_t n,uint64_t b,uint64_t m) {
		return a>=b ? a-b<m:b-a<n;
	}
	const Binding* range(uint64_t va,uint64_t size,bool write) const {
		if (!fActive || fTicket.cookie || !va || va>=kVaLimit || !size || size>kVaLimit-va)
			return nullptr;
		for (unsigned i=0;i<fJob.count;++i) {
			const auto& b=fCopies[i];
			if (va>=b.gpuVa && va+size<=b.gpuVa+b.bytes && b.writable==write) return &b;
		}
		return nullptr;
	}
	bool checkPool(const RcsIrisPool& p) const {
		if (!p.denied || !p.count || p.count>64 || p.pat>3
			|| p.tables.device.bytes<8*kGpuPage) return false;
		const FrameSpan spans[]{p.tables,p.inputs,p.outputs};
		for (unsigned i=0;i<3;++i) {
			const auto x=spans[i].device;
			const auto at=uintptr_t(spans[i].cpu);
			if (!at || (at&4095) || !x.bytes || (x.bytes&4095) || x.bytes>maxPayload
				|| at>UINTPTR_MAX-x.bytes || !validDmaPage(x.start)
				|| x.start>kVaLimit-x.bytes || overlap(at,x.bytes,uintptr_t(this),sizeof(*this)))
				return false;
			for (unsigned j=0;j<i;++j) {
				const auto& s=spans[j];
				if (overlap(at,x.bytes,uintptr_t(s.cpu),s.device.bytes)
					|| overlap(x.start,x.bytes,s.device.start,s.device.bytes)) return false;
			}
			for (size_t j=0;j<p.count;++j) {
				const auto d=p.denied[j];
				if (!d.bytes || d.bytes>kVaLimit || d.start>kVaLimit-d.bytes
					|| overlap(x.start,x.bytes,d.start,d.bytes)) return false;
			}
		}
		return true;
	}
	template<unsigned N> bool add(Slot (&items)[N],unsigned& size,uint32_t key) {
		for (unsigned i=0;i<size;++i) if (items[i].key==key) return true;
		if (size==N || fUsed>=fTables.device.bytes/kGpuPage) return false;
		items[size++]={key,fUsed++};
		return true;
	}
	bool reserve(uint32_t key) {
		return add(fDir,fDirs,key>>9) && add(fLeaf,fLeaves,key);
	}
	bool materialize(bool check) const {
		const auto link=[&](unsigned i){ return (fTables.device.start+i*kGpuPage)|3; };
		const auto scratch=leafEntry(fTables.device.start+5*kGpuPage,fPat,false);
		const auto commit=[&](unsigned n) {
			auto* page=fTables.cpu+n*512;
			if (check) return !__builtin_memcmp(page,fPage,sizeof(fPage));
			__builtin_memcpy(page,fPage,sizeof(fPage));
			return true;
		};
		fillPage(fPage,0);
		if (!commit(5)) return false;
		fillPage(fPage,scratch);
		if (!commit(4)) return false;
		fillPage(fPage,link(4));
		if (!commit(3)) return false;
		fillPage(fPage,link(3));
		if (!commit(2)) return false;
		for (unsigned i=0;i<fDirs;++i) fPage[fDir[i].key]=link(fDir[i].index);
		if (!commit(1)) return false;
		fillPage(fPage,link(2));
		fPage[0]=link(1);
		if (!commit(0)) return false;
		for (unsigned i=0;i<fDirs;++i) {
			fillPage(fPage,link(4));
			for (unsigned j=0;j<fLeaves;++j) {
				const auto& t=fLeaf[j];
				if ((t.key>>9)==fDir[i].key) fPage[t.key&511]=link(t.index);
			}
			if (!commit(fDir[i].index)) return false;
		}
		for (unsigned i=0;i<fLeaves;++i) {
			fillPage(fPage,scratch);
			const auto base=uint64_t(fLeaf[i].key)<<21;
			const auto end=base+(2u<<20);
			for (unsigned j=0;j<fJob.count;++j) {
				const auto& o=fCopies[j];
				const auto finish=o.gpuVa+o.bytes;
				if (finish<=base || o.gpuVa>=end) continue;
				const auto stop=finish<end ? finish:end;
				for (auto va=o.gpuVa>base ? o.gpuVa:base;va<stop;va+=kGpuPage)
					fPage[(va-base)/kGpuPage]=leafEntry(fDma[j]+va-o.gpuVa,fPat,o.writable);
			}
			if (!commit(fLeaf[i].index)) return false;
		}
		return true;
	}
	Job fJob{};
	Ticket fTicket{},fDone{};
	FrameSpan fTables{},fInputs{},fOutputs{};
	uint64_t fRevision=0;
	Binding fCopies[maxObjects]{};
	// File-owned mutable kernel staging. The public Binding view
	// restricts writes by the provider to the explicit copyback above.
	const void* fCpu[maxObjects]{};
	uint64_t fDma[maxObjects]{};
	Slot fDir[maxDirs]{},fLeaf[maxLeaves]{};
	mutable uint64_t fPage[512]{};
	uint64_t fInputBytes=0,fOutputBytes=0,fClosed=0;
	unsigned fPat=0,fDirs=0,fLeaves=0,fUsed=0;
	friend class NativeRcsIrisBacking;
	bool fActive=false,fExpanded=false,fChainedXor=false;
};
}
#endif
