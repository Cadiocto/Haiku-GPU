// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_IRIS_QUEUE_H
#define RENKU_RUN002_RCS_IRIS_QUEUE_H
#include "NativeRcsIrisBacking.h"
#include "RcsExeclist.h"
#include "NativeRcsParkLease.h"
#ifdef N150_DESKTOP_IRIS
namespace n150_copy {

// The retained owner has pinned its GGTT window and bound the private
// snapshot. Recheck all 18 GGTT entries, including the independent HWSP,
// under the platform pin. No user pointer or ioctl address is accepted.
class NativeRcsIrisQueue {
	using Ticket=rcs_file::Ticket;
	using Event=rcs_file::Event;
public:
	// The display epoch owns the DMA domain. The GGTT grant has an
	// independent serial, even across consecutive jobs in the same VM.
	using Mapped=bool (*)(void*,uint64_t epoch,uint64_t serial,const Ticket&,GgttSpan,GgttSpan,
		const DmaPage (&)[kRcsGlobalPages],GgttSpan,uint64_t);
	NativeRcsIrisQueue()=default;
	NativeRcsIrisQueue(const NativeRcsIrisQueue&)=delete;
	NativeRcsIrisQueue& operator=(const NativeRcsIrisQueue&)=delete;

	// The separate fixed draw already used one hardware descriptor tag
	// and one GGTT grant. Carry forward both lower bounds before the first
	// file. Otherwise an independent queue would reuse descriptor tag 1.
	bool inherit(const RcsParkReturn& proof,uint64_t epoch) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fOwner || fQueue.fLost || fQueue.fJob.epoch || fQueue.fTag
			|| fLastGrant || fEpoch || !proof.valid(epoch) || proof.tag>2044
			|| proof.serial>UINT64_MAX-2) return false;
		fQueue.fTag=proof.tag;
		fLastGrant=proof.serial;
		return true;
	}

	// An unsuccessful operation after acquisition retains the gate.
	// Retrying a failed LOAD or unbinding an uncertain job is forbidden.
	Event start(NativeRcsIrisBacking& b,const Ticket& t,RcsKernelBinding io,
		Mapped check,int64_t deadline) {
		rcs_detail::Transaction lock(fBusy);
		auto& q=fQueue;
		if (!lock.acquired || fOwner || q.fLost || q.fJob.epoch || q.fTag>=2046
			|| !check || !io.cookie || !io.regs || !io.hwsp || !io.acquire
			|| !io.exclusive || !io.enter || !io.leave || !io.refreshStatus
			|| !io.bindStatus || !io.park || !io.unbind || !io.release || !io.clock
			|| !b.fBound || !b.fCheckFine || b.fContradiction || !b.fVm.pending(t)
			|| !b.fCold.fResources.aux || !irisColdControlSlot(b.fCold.fSlot,t.sequence)
			|| (uintptr_t(io.regs)|uintptr_t(io.hwsp))%kGpuPage
			|| uintptr_t(io.regs)==uintptr_t(io.hwsp) || !io.status.offset
			|| !ggttSpan(io.status) || io.status.bytes!=kGpuPage || io.status.offset%kGpuPage
			|| overlaps(io.status,b.fCold.fRing) || overlaps(io.status,b.fCold.fContext)
			|| !b.fVm.separateGlobal({const_cast<uint64_t*>(io.hwsp),io.statusDma})
			|| !b.fVm.independent(const_cast<uint32_t*>(io.regs),kGpuPage))
			return Event::Refused;
		for (const auto& page:b.fCold.fPages)
			if (page.dma==io.statusDma || uintptr_t(page.cpu)==uintptr_t(io.hwsp)
				|| uintptr_t(page.cpu)==uintptr_t(io.regs)) return Event::Refused;
		const auto now=io.clock(io.cookie);
		if (now<0 || deadline<=now || deadline==INT64_MAX) return Event::Refused;
		const auto e=io.acquire(io.cookie);
		if (!e) return Event::Refused;
		fOwner=&b;
		fTicket=t;
		fMapped=check;
		fLast=now;
		fLimit=deadline;
		fEvicted=false;
		q.fIris=this;
		q.fIo=io;
		q.fJob={};
		q.fJob.epoch=e;
		q.fSeen=q.fConsumed=q.fCursor=q.fEndStatus=0;
		q.fEvents[0]=q.fEvents[1]=0;
		q.fUnbound=q.fIsParked=false;
		const auto& c=b.fCold;
		const RcsDispatch dispatch{{t.cookie,t.generation,0,uint32_t(t.sequence),c.fContextId},
			{c.fRoot,c.fBatch,c.fContext.offset},e,c.fSlot};
		if (e<=fLastGrant || !mapped() || !io.bindStatus(io.cookie,e,io.status)
			|| !mapped() || !q.publish(dispatch)) return lost();
		return Event::Queued;
	}

	// A caller timeout cannot cancel a retained hardware operation.
	Event poll(const Ticket& t) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || !fOwner || !same(t) || fEvicted) return Event::Refused;
		if (!mapped()) return lost();
		RcsObservation proof{};
		auto& q=fQueue;
		const auto status=q.observe(proof);
		if (status==RcsPoll::Pending) return mapped()?Event::Pending:lost();
		if (status!=RcsPoll::Completed || !proof.switchedAwayAndIdle || !proof.orderedWriteback
			|| proof.completed.epoch!=q.fJob.epoch || proof.completed.ticket.handle!=t.cookie
			|| proof.completed.ticket.serial!=t.generation || proof.completed.ticket.sequence!=t.sequence
			|| !mapped() || !q.detach(q.fJob.epoch) || !q.fUnbound || !q.current())
			return lost();
		fLastGrant=q.fJob.epoch;
		fEpoch=fOwner->fDomain.epoch;
		fEvicted=true;
		// The backing independently requests this exact retirement. After
		// CPU sync it checks the ring, fine-fence, private state and SSBO
		// before returning any writable GEM bytes.
		if (!fOwner->restore(fEpoch,t) || !q.current()
			|| !q.fIo.release(q.fIo.cookie,fLastGrant)) return lost();
		fOwner=nullptr;
		fMapped=nullptr;
		q.fJob={};
		q.fIo={};
		q.fIris=nullptr;
		return Event::Completed;
	}
	bool retired(uint64_t e,const Ticket& t) const {
		return e && e==fEpoch && fEvicted && same(t)
			&& fQueue.fUnbound && fQueue.fIsParked && !fQueue.fLost;
	}
	// Reserve capacity for both slots before disturbing the display.
	// Never discover tag exhaustion after the VM has been bound.
	bool available(unsigned slot) const {
		return slot<=1 && !retained() && !fQueue.fJob.epoch
			&& fQueue.fTag<=2044+slot;
	}
	bool retained() const { return fBusy || fOwner || fQueue.fLost; }
private:
	friend class RcsExeclist;
	bool same(const Ticket& t) const {
		return fTicket.cookie==t.cookie && fTicket.generation==t.generation
			&& fTicket.sequence==t.sequence;
	}
	Event lost() { fQueue.fLost=true; return Event::Lost; }
	uint64_t ring() const { return fOwner->fCold.fRing.offset; }
	bool mapped() {
		auto& q=fQueue;
		const auto& io=q.fIo;
		if (!fOwner || !fMapped || !q.current() || !fOwner->live(fOwner->fDomain.epoch)
			|| !fOwner->fVm.pending(fTicket) || fOwner->fContradiction) return false;
		const auto& c=fOwner->fCold;
		const auto now=io.clock(io.cookie);
		if (now<fLast || now>=fLimit) return false;
		fLast=now;
		return fMapped(io.cookie,fOwner->fDomain.epoch,q.fJob.epoch,fTicket,c.fRing,c.fContext,c.fPages,
			io.status,io.statusDma) && q.current();
	}
	bool preLoad() const {
		const auto& b=*fOwner;
		const auto& c=b.fCold;
		const auto& j=fQueue.fJob;
		RcsIrisStep step{};
		return b.fBound && b.fCheckFine && !b.fContradiction && b.fVm.pending(fTicket)
			&& j.view.root==c.fRoot && j.view.batchVa==c.fBatch
			&& j.view.contextGgtt==c.fContext.offset && j.variant==c.fSlot
			&& c.preimage(b.fVm,fTicket)
			&& c.controlStep(b.fVm,fTicket,b.fRetired,b.fProgram,step);
	}
	RcsExeclist fQueue;
	NativeRcsIrisBacking* fOwner=nullptr;
	Ticket fTicket{};
	Mapped fMapped=nullptr;
	int64_t fLast=0,fLimit=0;
	uint64_t fEpoch=0,fLastGrant=0;
	bool fBusy=false,fEvicted=false;
};
}
#endif
#endif
