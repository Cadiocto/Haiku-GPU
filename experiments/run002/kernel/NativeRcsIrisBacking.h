// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_BACKING_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_BACKING_H
#include <KernelExport.h>
#include "NativeRcsIrisVm.h"
#ifdef N150_DESKTOP_IRIS
#include "rcs/RcsContext.h"
#endif
#include "NativeCache.h"
#include "PinnedCopyMemory.h"
#include "VtdMapPlan.h"
#include "VtdPredecessor.h"

namespace n150_copy {
// One extension of the *unpublished* display plan, never a new DMA root.
// building() must prove the original root and unchanged predecessor,
// no device walk through this plan and ownership of the entire grant.
// active() verifies this exact seal and current peer ownership.
// detached() proves a discarded plan or complete old-root restoration.
// retired() must verify both the hardware ticket and full eviction.
struct RcsIrisDomain {
	void* cookie;
	uint64_t epoch;
	DmaRange grant,boot;
	CopyMemoryPolicy policy;
	const VtdPredecessor* prior;
	VtdAw walk;
	bool (*building)(void*,uint64_t);
	bool (*active)(void*,uint64_t);
	bool (*detached)(void*,uint64_t);
	bool (*retired)(void*,uint64_t,const rcs_file::Ticket&);
};

// Keep the object and all area IDs resident through detach. No clients or
// kernel GEM areas are mapped into the hardware. Separate read-only table,
// read-only data and writable data runs have unmapped guards on both sides.
class NativeRcsIrisBacking {
public:
	NativeRcsIrisBacking()=default;
	NativeRcsIrisBacking(const NativeRcsIrisBacking&)=delete;
	NativeRcsIrisBacking& operator=(const NativeRcsIrisBacking&)=delete;

	status_t reserve(RcsIrisDomain d,VtdMapPlan& unpublished,
		unsigned tables,unsigned inputs,unsigned outputs,unsigned pat) {
		if (fTried) return B_BUSY;
		if (!d.cookie || !d.epoch || !d.building || !d.active || !d.detached || !d.retired
			|| !d.prior || !d.prior->count || d.prior->count>VtdPredecessor::maximum
			|| !validCopyMemoryPolicy(d.policy) || d.policy.host.limit!=kVaLimit
			|| d.policy.device.limit!=kVaLimit || !vtdRange(d.boot,kVaLimit)
			|| !vtdRange(d.grant,kVaLimit) || vtdOverlap(d.grant,d.boot)
			|| tables<8 || tables>NativeRcsIrisVm::maxTables || !inputs || !outputs
			|| (uint64_t(inputs)+outputs)*kGpuPage>NativeRcsIrisVm::maxPayload || pat>3
			|| (tables+inputs+outputs+4)*kGpuPage!=d.grant.bytes
			|| unpublished.count>=VtdMapPlan::kCapacity
			|| !vtdSlTableCount(unpublished.maps,unpublished.count,39,d.walk)
			|| !d.building(d.cookie,d.epoch)) return B_BAD_VALUE;
		for (size_t j=0;j<d.policy.host.count;++j)
			if (vtdOverlap(d.grant,d.policy.host.ranges[j])) return B_NOT_ALLOWED;
		for (size_t j=0;j<d.policy.device.count;++j)
			if (vtdOverlap(d.grant,d.policy.device.ranges[j])) return B_NOT_ALLOWED;
		for (size_t j=0;j<d.prior->count;++j)
			if (!validDmaPage(d.prior->pages[j].physical)
				|| intersectsDmaPage(d.prior->pages[j].physical,d.grant)) return B_NOT_ALLOWED;
		for (size_t j=0;j<unpublished.count;++j) {
			const auto& m=unpublished.maps[j];
			if (vtdOverlap(d.grant,{m.iova,m.pageCount*kGpuPage})
				|| vtdOverlap(d.grant,{m.physical,m.pageCount*kGpuPage})) return B_NOT_ALLOWED;
			for (size_t k=0;k<j;++k)
				if (vtdSlContainsPage(m,unpublished.maps[k].physical)
					|| vtdSlContainsPage(unpublished.maps[k],m.physical)) return B_BAD_DATA;
		}
		fTried=true;
		fDomain=d;
		fDraft=unpublished;
		fPool.denied=fDenied;
		fPool.count=d.policy.device.count;
		fPool.pat=pat;
		for (size_t i=0;i<fPool.count;++i) fDenied[i]=d.policy.device.ranges[i];
		const unsigned counts[]{tables,inputs,outputs};
		auto at=d.grant.start+kGpuPage;
		for (unsigned i=0;i<3;++i) {
			const auto rc=pin(i,at,counts[i]);
			if (rc!=B_OK) return rc;
			at+=(counts[i]+1)*kGpuPage;
		}
		if (at!=d.grant.start+d.grant.bytes
			|| !vtdSlTableCount(fDraft.maps,fDraft.count,39,d.walk)
			|| !d.building(d.cookie,d.epoch)) return B_NOT_ALLOWED;
		unpublished=fDraft;
		fMapped=true;
		return B_OK;
	}
	const NativeRcsIrisVm* snapshot(uint64_t e,const rcs_file::Job& job) {
		if (fScrubbing || !live(e) || fVm.image() || !fVm.snapshot(job,fPool)) return nullptr;
#ifdef N150_DESKTOP_IRIS
		if ((job.slot==1 && job.bytes==kCompactBytes && !expandRepeat())
			|| (job.slot==0 && job.sequence==5 && !expandReader())) {
			(void)fVm.cancel();
			return nullptr;
		}
#endif
		if (live(e)) return &fVm;
		(void)fVm.cancel();
		return nullptr;
	}
	// The owner must validate the private commands and addresses before
	// bind(). After this point a lost posting read retains the binding.
#ifdef N150_DESKTOP_IRIS
	// Mesa initializes the reader before submitting the writer's first
	// draw. The transition is local to this file and PPGTT. Prove the
	// shaderless reader pair from its actual eviction, not user lengths,
	// then permit private inspection. Publication still needs controlStep.
	bool writerTransition(const rcs_file::Job& job,const rcs_file::Ticket& prior,
		uint32_t reader) const {
		const auto& last=fRetired;
		return releasable() && fVm.lastCompleted(prior) && !fCheckFine
			&& !fContradiction && !fHaveSetup && !fPendingStep.cookie
			&& reader && last.reader==reader && last.context==reader && last.context!=job.context
			&& job.context && job.vm && job.vm==last.vm && job.generation==last.generation
			&& prior.sequence==2 && last.sequence==2 && last.cookie==prior.cookie
			&& prior.generation==last.generation && last.root==fPool.tables.device.start
			&& last.fineSequence==1 && last.fineBo && last.scratchBo && last.auxBo
			&& last.state.aux && !last.state.buffer && !last.programBo && !last.targetBo
			&& job.sequence==3 && !job.slot && !job.previousCookie;
	}
	// Return to the original reader only after the writer and its
	// compute initializer were both verified and evicted. The file layer
	// must independently link all three waits to retired signal objects.
	bool readerTransition(const rcs_file::Job& job,const rcs_file::Ticket& prior,
		uint32_t writer) const {
		const auto& last=fRetired;
		return releasable() && fVm.lastCompleted(prior) && !fCheckFine
			&& !fContradiction && !fHaveSetup && !fPendingStep.cookie
			&& writer && last.context==writer && writer!=job.context
			&& job.context && last.reader==job.context && last.readerBo && last.readerFence
			&& job.vm && job.vm==last.vm && job.generation==last.generation
			&& prior.sequence==4 && last.sequence==4 && last.cookie==prior.cookie
			&& prior.generation==last.generation && last.root==fPool.tables.device.start
			&& last.fineSequence==1 && last.sharedScene && last.sharedImage.present()
			&& job.sequence==5 && !job.slot && job.previousCookie==prior.cookie;
	}
	// Diagnostic predicate only. It never authorizes a submission, mapping
	// or lease. It only compares metadata against a fully restored first
	// pair. Never infer object lifetime or command safety from a match.
	bool matchesSecondWriter(const rcs_file::Job& j,const rcs_file::Ticket& prior,
		uint32_t reader,const RcsIrisLane& writerPrior) const {
		const auto& last=fRetired;
		return releasable() && fVm.lastCompleted(prior) && !fCheckFine
			&& !fContradiction && !fHaveSetup && !fPendingStep.cookie
			&& last.firstPairRetired() && last.root==fPool.tables.device.start
			&& last.vm && j.vm==last.vm && last.reader==reader && j.context==last.writer
			&& last.generation && prior.generation==last.generation
			&& j.generation==last.generation && prior.sequence==last.sequence
			&& prior.cookie && prior.cookie==last.cookie && j.previousCookie==last.cookie
			&& !j.slot && j.sequence==6 && last.writerRender.bo==writerPrior.bo
			&& last.writerRender.fence==writerPrior.fence && last.writerRender.value==writerPrior.value
			&& last.sharedImage.matches(j,true);
	}
	// The owner must retain the GGTT pages until restore. Keep a value
	// copy so a temporary description cannot outlive its storage.
	// The resident owner retains the reference until restore or quarantine.
	bool bindIris(uint64_t e,const rcs_file::Ticket& t,const RcsIrisContext& cold,
		RcsIrisProgram program={}) {
		RcsIrisStep step{};
		if (!live(e) || !cold.intact(fVm,t) || !syncPinnedCpuPages(cold.fPages,kRcsGlobalPages)
			|| !live(e) || !cold.intact(fVm,t)) return false;
		if (cold.fResources.aux) {
			if (!cold.controlStep(fVm,t,fRetired,program,step)) return false;
		} else if (fRetired.sequence || program.bytes || program.size) return false;
		if (!bind(e,t)) return false;
		fProgram=program;
		fCold=cold;
		fCheckFine=true;
		return true;
	}
#endif
	bool bind(uint64_t e,const rcs_file::Ticket& t) {
		if (!live(e) || !fVm.image() || fBound || !sync(e,0,fVm.tables())
			|| !sync(e,1,fVm.inputs()/kGpuPage) || !sync(e,2,fVm.outputs()/kGpuPage)
			|| !live(e) || !fVm.bind(t)) return false;
		fBound=true;
		return true;
	}
	bool cancel(uint64_t e) { return e==fDomain.epoch && !fBound && fVm.cancel(); }
	// Receipt verification, hardware writeback, STOP, and full eviction
	// precede this callback. CPU cache maintenance cannot substitute them.
	bool restore(uint64_t e,const rcs_file::Ticket& done) {
		if (!fBound || !fVm.pending(done) || !live(e) || !fDomain.retired(fDomain.cookie,e,done)
			|| !sync(e,2,fVm.outputs()/kGpuPage) || !sync(e,0,fVm.tables())) return false;
#ifdef N150_DESKTOP_IRIS
		if (fCheckFine) {
			if (fContradiction || !sync(e,1,fVm.inputs()/kGpuPage)
				|| !syncPinnedCpuPages(fCold.fPages,1) || !live(e)) return false;
			// A proven eviction followed by a contradictory writeback
			// must never turn into success on a subsequent observation.
			RcsIrisStep step{};
			if (!fCold.fineVisible(fVm,done) || (fCold.fResources.aux
				&& !fCold.controlStep(fVm,done,fRetired,fProgram,step))) {
				fContradiction=true;
				return false;
			}
			// Only retain setup packets from a validated, evicted control
			// dispatch. No pointer into a retired snapshot may escape.
			const auto& job=*fVm.image();
			// Preserve only this reader's validated, evicted render setup
			// without its final fence. It is mutually exclusive with the
			// full compute replay stored below.
			if (job.sequence==1 && !job.slot && job.bytes==448 && job.count==4
				&& step.state.aux && !step.state.buffer && !step.state.shared)
				__builtin_memcpy(fSetup,job.objects[0].storage,kReaderPrefix);
			fHaveSetup=step.targetBo && job.bytes==kFullBytes;
			if (fHaveSetup) {
				const auto* batch=static_cast<const uint8_t*>(job.objects[0].storage);
				__builtin_memcpy(fSetup,batch,kSetupBytes);
				__builtin_memcpy(fDescriptor,batch+kSetupBytes+kLoadBytes,kLoadBytes);
			}
			fPendingStep=step;
		}
#endif
		if (!fDomain.retired(fDomain.cookie,e,done) || !live(e) || !fVm.restore(done))
			return false;
#ifdef N150_DESKTOP_IRIS
		if (fCheckFine) fRetired=fPendingStep;
		fPendingStep={};
		fProgram={};
		fCheckFine=false;
		fCold=RcsIrisContext{};
#endif
		fBound=false;
		return true;
	}
	// The first snapshot may have been copied in full before the cold
	// command validator rejected it. There is no completion ticket to
	// release on this path. Clear only under the original peer loan,
	// after cancellation, before resuming BCS. A prior completed job
	// always keeps its ordinary retirement and release requirements.
	bool scrubRejected(uint64_t e) {
		if (!live(e) || !releasable() || fVm.fTicket.cookie || fVm.fDone.cookie)
			return false;
#ifdef N150_DESKTOP_IRIS
		if (fCheckFine || fContradiction || fHaveSetup || fProgram.bytes
			|| fPendingStep.cookie || fRetired.cookie) return false;
#endif
		if (fVm.fJob.generation && !clearBanks(e,nullptr)) return false;
		fVm.forget();
		fScrubbing=false;
		return true;
	}
	// Called under the same owner lock as snapshot/restore. Do not
	// advance the generation on a partial scrub or loss of the lease.
	bool releaseGeneration(uint64_t e,const rcs_file::Ticket& last) {
		if (fBound || !fVm.lastCompleted(last) || !live(e)
			|| !fDomain.retired(fDomain.cookie,e,last)) return false;
		if (!clearBanks(e,&last) || !fVm.releaseGeneration(last)) return false;
#ifdef N150_DESKTOP_IRIS
		fRetired={};
		fHaveSetup=false;
		__builtin_memset(fSetup,0,sizeof(fSetup));
		__builtin_memset(fDescriptor,0,sizeof(fDescriptor));
#endif
		fScrubbing=false;
		return true;
	}
	// A completed same-file batch is releasable but still dirty.
	// At an open boundary check the entire original VT-d plan including
	// permissions and guard holes and inspect all three private banks.
	bool cleanForOpen(void* owner,uint64_t epoch,const VtdMapPlan& plan) const {
		if (!fMapped || !releasable() || !owner || fDomain.cookie!=owner
			|| !epoch || fDomain.epoch!=epoch || plan.count!=fDraft.count
			|| !plan.count || plan.count>VtdMapPlan::kCapacity) return false;
#ifdef N150_DESKTOP_IRIS
		if (fCheckFine || fContradiction || fHaveSetup || fProgram.bytes
			|| fPendingStep.cookie || fRetired.cookie) return false;
#endif
		for (size_t j=0;j<plan.count;++j) {
			const auto& a=plan.maps[j];
			const auto& b=fDraft.maps[j];
			if (a.iova!=b.iova || a.physical!=b.physical || a.access!=b.access
				|| a.pageCount!=b.pageCount) return false;
		}
		const FrameSpan spans[]={fPool.tables,fPool.inputs,fPool.outputs};
		for (const auto& bank:spans) {
			const volatile uint64_t* cpu=bank.cpu;
			if (!cpu || !bank.device.bytes) return false;
			for (uint64_t i=0;i<bank.device.bytes/sizeof(*cpu);++i)
				if (cpu[i]) return false;
		}
		return true;
	}
	bool reserved() const { return fMapped; }
	bool releasable() const { return !fBound && !fVm.image() && !fScrubbing; }
	status_t discard() {
		if (!releasable() || (fMapped && !fDomain.detached(fDomain.cookie,fDomain.epoch)))
			return B_BUSY;
		fMapped=false;
		for (auto& id:fAreas) if (id>=0) {
			if (delete_area(id)!=B_OK) return B_BUSY;
			id=-1;
		}
		return B_OK;
	}
private:
	friend class NativeRcsIrisQueue;
	bool clearBanks(uint64_t e,const rcs_file::Ticket* last) {
		const auto held=[&] {
			return (!last || fDomain.retired(fDomain.cookie,e,*last)) && live(e);
		};
		fScrubbing=true;
		for (unsigned i=0;i<3;++i) {
			auto& b=span(i);
			const auto pages=b.device.bytes/kGpuPage;
			if (!sync(e,i,pages) || !held()) return false;
			__builtin_memset(b.cpu,0,b.device.bytes);
			if (!sync(e,i,pages)) return false;
		}
		return held();
	}
	bool live(uint64_t e) const {
		return fMapped && e==fDomain.epoch && fDomain.active(fDomain.cookie,e);
	}
	FrameSpan& span(unsigned i) {
		return !i ? fPool.tables:i==1 ? fPool.inputs:fPool.outputs;
	}
	static bool address(const uint64_t* cpu,uint64_t& pa) {
		physical_entry entry{};
		if (get_memory_map(cpu,kGpuPage,&entry,1)!=B_OK
			|| entry.size!=kGpuPage || !validDmaPage(entry.address)) return false;
		pa=entry.address;
		return true;
	}
	bool sync(uint64_t e,unsigned i,unsigned n) {
		const auto& b=span(i);
		if (n>b.device.bytes/kGpuPage) return false;
		DmaPage pages[32];
		size_t run=0,used=0;
		for (unsigned j=0;j<n;++j) {
			const auto bus=b.device.start+j*kGpuPage;
			while (run<fDraft.count && fDraft.maps[run].iova+fDraft.maps[run].pageCount*kGpuPage<=bus)
				++run;
			if (run>=fDraft.count) return false;
			const auto& m=fDraft.maps[run];
			auto* cpu=b.cpu+j*512;
			uint64_t pa=0;
			if (bus<m.iova || !address(cpu,pa) || pa!=m.physical+(bus-m.iova)) return false;
			pages[used++]={cpu,bus};
			if (used==32 || j+1==n) {
				if (!live(e) || !syncPinnedCpuPages(pages,used)) return false;
				used=0;
			}
		}
		return live(e);
	}
	status_t pin(unsigned i,uint64_t bus,unsigned n) {
		const auto& d=fDomain;
		if (!d.building(d.cookie,d.epoch)) return B_NOT_ALLOWED;
		const auto bytes=n*kGpuPage;
		void* cpu=nullptr;
		fAreas[i]=create_area("N150 Iris private VM",&cpu,B_ANY_KERNEL_ADDRESS,
			bytes,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if (fAreas[i]<0) return fAreas[i];
		const auto start=uintptr_t(cpu);
		if (!start || (start&4095) || start>UINTPTR_MAX-bytes) return B_BAD_DATA;
		for (unsigned j=0;j<i;++j) {
			const auto& b=span(j);
			const auto prior=uintptr_t(b.cpu);
			if (start<prior+b.device.bytes && prior<start+bytes) return B_BAD_DATA;
		}
		auto* data=static_cast<uint64_t*>(cpu);
		span(i)={data,{bus,bytes}};
		size_t pos=0;
		while (pos<fDraft.count && fDraft.maps[pos].iova<bus) ++pos;
		const auto first=pos;
		for (unsigned j=0;j<n;++j) {
			uint64_t pa=0;
			if (!address(data+j*512,pa) || d.prior->contains(pa)
				|| intersectsDmaPage(pa,d.grant) || intersectsDmaPage(pa,d.boot))
				return B_BAD_DATA;
			for (size_t k=0;k<d.policy.host.count;++k)
				if (intersectsDmaPage(pa,d.policy.host.ranges[k])) return B_NOT_ALLOWED;
			for (size_t k=0;k<fDraft.count;++k) {
				const auto& m=fDraft.maps[k];
				if (vtdSlContainsPage(m,pa) || intersectsDmaPage(pa,{m.iova,m.pageCount*kGpuPage}))
					return B_BAD_DATA;
			}
			if (pos>first) {
				auto& last=fDraft.maps[pos-1];
				if (last.physical+last.pageCount*kGpuPage==pa) {
					++last.pageCount;
					continue;
				}
			}
			if (fDraft.count>=VtdMapPlan::kCapacity) return B_NO_MEMORY;
			for (auto k=fDraft.count;k>pos;--k) fDraft.maps[k]=fDraft.maps[k-1];
			fDraft.maps[pos++]={bus+j*kGpuPage,pa,i==2 ? VtdAccess::ReadWrite:VtdAccess::Read};
			++fDraft.count;
		}
		if (!d.building(d.cookie,d.epoch)) return B_NOT_ALLOWED;
		__builtin_memset(data,0,bytes);
		return B_OK;
	}
#ifdef N150_DESKTOP_IRIS
	// Mesa's captured control repeat omits setup and IDD load. RCS0 was
	// evicted, so restore those packets in the private batch only. The
	// complete result passes the ordinary cold parser before any LOAD.
	static constexpr unsigned kSetupBytes=564,kLoadBytes=16,kCompactBytes=184;
	static constexpr unsigned kFullBytes=kSetupBytes+kCompactBytes+kLoadBytes+4;
	static constexpr unsigned kReaderPrefix=420;
	bool expandReader() {
		auto& job=fVm.fJob;
		const auto& last=fRetired;
		if (fHaveSetup || !last.cookie || job.previousCookie!=last.cookie
			|| last.generation!=job.generation || last.reader!=job.context
			|| last.context==job.context || !last.sharedScene || !last.sharedImage.matches(job,false)
			|| last.vm!=job.vm || last.root!=fVm.root() || last.sequence!=4
			|| job.count!=12 || job.bytes!=1288 || job.objects[0].bytes!=131072)
			return false;
		auto* batch=static_cast<uint8_t*>(const_cast<void*>(job.objects[0].storage));
		// Remove only a zero alignment DWORD. Refuse nonzero slack
		// before shifting any bytes of the read-only private copy.
		constexpr unsigned used=1284;
		for (unsigned i=used;i<job.objects[0].bytes;++i) if (batch[i]) return false;
		for (unsigned i=used;i;--i) batch[i-1+kReaderPrefix]=batch[i-1];
		__builtin_memcpy(batch,fSetup,kReaderPrefix);
		job.bytes=used+kReaderPrefix;
		fVm.fExpanded=true;
		return true;
	}
	bool expandRepeat() {
		auto& job=fVm.fJob;
		const auto& last=fRetired;
		if (!fHaveSetup || !last.cookie || job.previousCookie!=last.cookie
			|| last.generation!=job.generation || last.context!=job.context
			|| last.vm!=job.vm || last.root!=fVm.root() || last.sequence<2
			|| job.slot!=1 || !irisColdControlSlot(job.slot,job.sequence) || job.sequence!=last.sequence+1
			|| job.objects[0].bytes<kFullBytes) return false;
		auto* batch=static_cast<uint8_t*>(const_cast<void*>(job.objects[0].storage));
		// Copy into disjoint ranges before overwriting the original prefix.
		static_assert(kSetupBytes>=kCompactBytes);
		__builtin_memcpy(batch+kSetupBytes,batch,kLoadBytes);
		__builtin_memcpy(batch+kSetupBytes+kLoadBytes,fDescriptor,kLoadBytes);
		__builtin_memcpy(batch+kSetupBytes+2*kLoadBytes,batch+kLoadBytes,kCompactBytes-kLoadBytes);
		__builtin_memcpy(batch,fSetup,kSetupBytes);
		__builtin_memset(batch+kFullBytes-4,0,4);
		job.bytes=kFullBytes;
		fVm.fExpanded=true;
		fVm.fChainedXor=last.resultXor;
		return true;
	}
	uint8_t fSetup[kSetupBytes]{},fDescriptor[kLoadBytes]{};
	bool fHaveSetup=false;
	RcsIrisContext fCold;
	RcsIrisStep fRetired{},fPendingStep{};
	RcsIrisProgram fProgram{};
	bool fCheckFine=false,fContradiction=false;
#endif
	NativeRcsIrisVm fVm;
	RcsIrisDomain fDomain{};
	RcsIrisPool fPool{};
	DmaRange fDenied[64]{};
	area_id fAreas[3]{-1,-1,-1};
	VtdMapPlan fDraft{};
	bool fTried=false,fMapped=false,fBound=false,fScrubbing=false;
};
}
#endif
