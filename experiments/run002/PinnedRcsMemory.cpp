// SPDX-License-Identifier: MIT
#include "PinnedRcsMemory.h"
#include "MapPinnedPages.h"
#include "RcsExeclist.h"
#include "BcsCsb.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisQueue.h"
#endif

namespace n150_copy {
bool PinnedRcsMemory::staged() const
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && fStaged;
}

int32_t PinnedRcsMemory::stageBound(DmaOwner owner,const CopyMemoryPolicy& policy,
	unsigned pat,unsigned variant,RcsVertexSource source,RcsBoTicket ticket,void* retained)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fArea>=0 || fOwner.drop) return B_BUSY;
	if (!source.cookie || !source.capture || !ticket.handle || !ticket.serial || (ticket.offset&3)
		|| ticket.sequence<=fLastBoundSequence || ticket.sequence==UINT32_MAX
		|| !ticket.nonce || ticket.nonce==UINT32_MAX || pat>3 || variant>3
		|| !owner.mapPinnedPageAccess || !owner.seal) return B_BAD_VALUE;
	uint32_t words[12]{};
	if (!source.capture(source.cookie,ticket.handle,ticket.serial,ticket.offset,words)
		|| !matchesRcsVertices(words,variant)) return B_BAD_DATA;

	const auto result=stageImage(owner,policy,pat,variant,ticket.sequence,ticket.nonce,retained);
	if (result!=B_OK) return result;
	// Bind only the captured words. The producer's pages and rounded tail
	// never become addressable from the private VM. Verify all other bytes
	// and every PTE again after the copy and again at arm.
	auto* vertices=reinterpret_cast<uint32_t*>(fPages[kRcsBatchPage+3].cpu);
	for (unsigned i=0;i<12;++i) vertices[i]=words[i];
	if (!validateRcsProofImage(fPages,pat,variant,ticket.sequence,ticket.nonce)
		|| !fOwner.stillUsable(fOwner.cookie)) {
		const auto cleaned=clearImage();
		return cleaned==B_OK ? B_BAD_DATA : cleaned;
	}
	fBound=ticket;
	fLastBoundSequence=ticket.sequence;
	return B_OK;
}

bool PinnedRcsMemory::matches(RcsBoTicket ticket) const
{
	return fBound.handle && ticket.handle==fBound.handle && ticket.serial==fBound.serial
		&& ticket.offset==fBound.offset && ticket.sequence==fBound.sequence && ticket.nonce==fBound.nonce;
}

int32_t PinnedRcsMemory::stage(DmaOwner owner,const CopyMemoryPolicy& policy,
	unsigned pat,unsigned variant,uint32_t sequence,uint32_t nonce)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired) return B_BUSY;
	return stageImage(owner,policy,pat,variant,sequence,nonce);
}

int32_t PinnedRcsMemory::stageImage(DmaOwner owner,const CopyMemoryPolicy& policy,
	unsigned pat,unsigned variant,uint32_t sequence,uint32_t nonce,void* retained)
{
	if (fArea >= 0 || fOwner.drop) return B_BUSY;
	if (pat > 3 || variant > 3 || !sequence || sequence == UINT32_MAX
		|| !nonce || nonce == UINT32_MAX || !owner.hold || !owner.drop || !owner.stillUsable
		|| !owner.mapPinnedPage || !validCopyMemoryPolicy(policy)) return B_BAD_VALUE;
	if (!owner.hold(owner.cookie)) return B_NOT_SUPPORTED;
	fOwner = owner;
	void* cpu = retained;
	const auto fail = [&](status_t reason) {
		const auto cleaned = clearImage();
		return cleaned == B_OK ? reason : cleaned;
	};
	if (!retained) {
		const auto id = create_area("N150 RCS private image",&cpu,B_ANY_KERNEL_ADDRESS,
			(kRcsVmPages+kRcsGlobalPages)*kGpuPage,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if (id < B_OK) return fail(id);
		fArea = id;
	} else if (!owner.mapPinnedPageAccess || !owner.seal) return fail(B_BAD_VALUE);
	constexpr unsigned total=kRcsVmPages+kRcsGlobalPages;
	uint64_t addresses[total]{};
	// Deny second-level writes to the private VM tables, scratch, commands,
	// vertices, shaders and global ring. The saved context includes ppHWSP.
	if (!mapPinnedPages(cpu,total,owner,policy,addresses,[](unsigned index) {
			return index==kRcsTargetPage || index==kRcsReceiptPage || index>kRcsVmPages;
		})
		|| !owner.stillUsable(owner.cookie)) return fail(B_BAD_DATA);
	auto& pages=fPages;
	for (unsigned i=0;i<total;++i) {
		auto& page=i<kRcsVmPages ? pages[i] : fGlobals[i-kRcsVmPages];
		page={reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(cpu)+i*kGpuPage),addresses[i]};
	}
	if (!stageRcsProof(pages,pat,variant,policy.device.ranges,policy.device.count,sequence,nonce)
		|| !owner.stillUsable(owner.cookie)) return fail(B_BAD_DATA);
	fPat=pat; fVariant=variant; fSequence=sequence; fNonce=nonce;
	fStaged=true;
	return B_OK;
}

bool PinnedRcsMemory::stageContext(const RcsContextProfile& profile,GgttSpan ring,
	GgttSpan context,RcsGgttLease lease,RcsPageSync sync)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || !fStaged || fPublished || fLost || !sync || fGgtt.revoke || !lease.install
		|| !lease.live || !lease.revoke || !fOwner.stillUsable(fOwner.cookie)
		|| !buildRcsContext(profile,ring,context,kRcsBase,fGlobals,fPages)
		|| !sync(fGlobals,kRcsGlobalPages) || !fOwner.stillUsable(fOwner.cookie)) return false;
	uint64_t generation=0;
	const bool installed=lease.install(lease.cookie,ring,context,fGlobals,generation);
	// Never inherit cleanup rights to an existing claimant's PTEs.
	if (!generation) {
		if (installed) fLost=true; // uncertain backing, no safe revoke
		return false;
	}
	fGgtt=lease;
	fGeneration=generation;
	fProfile=profile; fRing=ring; fContext=context;
	fContextReady=installed && lease.live(lease.cookie,generation) && fOwner.stillUsable(fOwner.cookie);
	return fContextReady;
}

bool PinnedRcsMemory::armBound(RcsBoTicket ticket,RcsNativeView& out,RcsPageSync sync)
{
	out={};
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && matches(ticket) && armImage(out,sync);
}

bool PinnedRcsMemory::arm(RcsNativeView& out,RcsPageSync sync)
{
	out={};
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && !fBound.handle && armImage(out,sync);
}

bool PinnedRcsMemory::leasesHeld() const
{
	return fGeneration && fGgtt.live(fGgtt.cookie,fGeneration)
		&& fOwner.stillUsable(fOwner.cookie);
}

bool PinnedRcsMemory::armImage(RcsNativeView& out,RcsPageSync sync)
{
	if (!fStaged || !fContextReady || fPublished || fLost || !sync || !leasesHeld()
		|| !sync(fPages,kRcsVmPages) || !leasesHeld()
		|| !sync(fGlobals,kRcsGlobalPages)) return false;
	// Sync is not command validation. Inspect the exact private mapping,
	// executable, untouched output and global image before exposing a view.
	// A lease check is an external callback and can make a late change
	// visible. No callback may intervene between validation and arm.
	if (!leasesHeld() || !validateRcsProofImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !validateRcsContext(fProfile,fRing,fContext,fGlobals,fPages)) return false;
	fPublished=true;
	out={fPages[0].dma,kRcsBase,fContext.offset};
	return true;
}

RcsCheck PinnedRcsMemory::retireBound(RcsBoTicket ticket,bool idle,bool ordered,RcsPageSync sync)
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && matches(ticket) ? retireImage(idle,ordered,sync) : RcsCheck::BadInput;
}

RcsCheck PinnedRcsMemory::retire(bool idle,bool ordered,RcsPageSync sync)
{
	rcs_detail::Transaction lock(fBusy);
	return !lock.acquired || fBound.handle ? RcsCheck::BadInput : retireImage(idle,ordered,sync);
}

RcsCheck PinnedRcsMemory::retireImage(bool idle,bool ordered,RcsPageSync sync)
{
	if (!fPublished || fRetired || fLost || !sync) return RcsCheck::BadInput;
	if (!leasesHeld()) { fLost=true; return RcsCheck::BadInput; }
	if (!idle || !ordered) return RcsCheck::Pending;
	const auto result=refresh(sync);
	if (result==RcsCheck::BadInput) fLost=true;
	if (result==RcsCheck::PixelMatch || result==RcsCheck::PixelMismatch) {
		fRetired=true;
		fRetireSync=sync;
		fResult=result;
	}
	return result;
}

RcsCheck PinnedRcsMemory::refresh(RcsPageSync sync)
{
	// A later visibility callback may expose a changed private page.
	// Sync BOTH views before checking the fixed image. Do not compare
	// saved LRCA state, which the hardware is allowed to modify.
	if (!sync(fPages,kRcsVmPages) || !leasesHeld()
		|| !sync(fGlobals,1) || !leasesHeld()
		|| !validateRcsFixedImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !validateRcsRing(fGlobals[0])) return RcsCheck::BadInput;
	const auto* receipt=reinterpret_cast<const volatile uint32_t*>(fPages[kRcsReceiptPage].cpu);
	for (unsigned i=4;i<kGpuPage/4;++i)
		if (receipt[i]) return RcsCheck::BadInput;
	// Even a final ownership callback can expose a late device change.
	// Recheck after it, especially on the last clear() before GGTT revoke.
	if (!leasesHeld() || !validateRcsFixedImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !validateRcsRing(fGlobals[0])) return RcsCheck::BadInput;
	for (unsigned i=4;i<kGpuPage/4;++i)
		if (receipt[i]) return RcsCheck::BadInput;
	return checkRcsProof(reinterpret_cast<const uint32_t*>(fPages[kRcsTargetPage].cpu),
		receipt,fVariant,fSequence,fNonce,true,true);
}

bool PinnedRcsMemory::recheck()
{
	if (fRetireSync && leasesHeld() && refresh(fRetireSync)==fResult) return true;
	// A previously observed receipt cannot become pending again.
	fLost=true;
	return false;
}

bool PinnedRcsMemory::readBound(RcsBoTicket ticket,uint32_t (&out)[1024])
{
	return readChecked(ticket,out,nullptr);
}

bool PinnedRcsMemory::readChecked(RcsBoTicket ticket,uint32_t (&out)[1024],RcsEngineOwner* owner)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || !matches(ticket) || !fStaged || !fRetired || fLost
		|| fResult!=RcsCheck::PixelMatch) return false;
	static_assert(sizeof(out)==kGpuPage);
	const auto dest=reinterpret_cast<uintptr_t>(out);
	if (dest>UINTPTR_MAX-(sizeof(out)-1)) return false;
	const auto overlapsOutput=[&](const void* p,size_t bytes) {
		const auto at=reinterpret_cast<uintptr_t>(p);
		return dest>=at ? dest-at<bytes : at-dest<sizeof(out);
	};
	if (overlapsOutput(this,sizeof(*this))) return false;
	for (const auto& page:fPages) if (overlapsOutput(page.cpu,kGpuPage)) return false;
	for (const auto& page:fGlobals) if (overlapsOutput(page.cpu,kGpuPage)) return false;
	if (!recheck()) return false;
	const auto* pixels=reinterpret_cast<const volatile uint32_t*>(fPages[kRcsTargetPage].cpu);
	for (unsigned i=0;i<1024;++i) fReadback[i]=pixels[i];
	// The last lease callback can report loss or expose a late write.
	// No caller-visible store until both the private copy and the
	// still-visible output agree, including receipt padding.
	const auto* receipt=reinterpret_cast<const volatile uint32_t*>(fPages[kRcsReceiptPage].cpu);
	bool valid=leasesHeld() && (!owner || owner->confirmWindow())
		&& validateRcsFixedImage(fPages,fPat,fVariant,fSequence,fNonce)
		&& validateRcsRing(fGlobals[0])
		&& checkRcsProof(fReadback,receipt,fVariant,fSequence,fNonce,true,true)==RcsCheck::PixelMatch;
	for (unsigned i=0;valid && i<1024;++i)
		valid=fReadback[i]==pixels[i] && (i<4 || !receipt[i]);
	if (valid) {
		for (unsigned i=0;i<1024;++i) out[i]=fReadback[i];
	} else fLost=true;
	for (auto& pixel:fReadback) pixel=0;
	return valid;
}

int32_t PinnedRcsMemory::clear()
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired ? clearImage() : B_BUSY;
}

int32_t PinnedRcsMemory::clearImage()
{
	if (fLost || (fPublished && !fRetired)) return B_BUSY;
	// Check once while every mapping still belongs to this generation.
	// A failed revoke may have removed some PTEs. Its retry must finish
	// restoring them before unpin, without reading any output again.
	if (fStaged && fRetired && !recheck()) return B_BUSY;
	fStaged=fContextReady=false;
	if (fGgtt.revoke) {
		if (!fGgtt.revoke(fGgtt.cookie,fGeneration)) return B_BUSY;
		fGgtt={}; fGeneration=0; fProfile={}; fRing={}; fContext={};
	}
	if (fOwner.drop) {
		if (!fOwner.drop(fOwner.cookie)) return B_BUSY;
		fOwner = {};
	}
	if (fArea >= 0) {
		const auto result = delete_area(fArea);
		if (result != B_OK) return result;
		fArea = -1;
	}
	for (auto& page:fPages) page={};
	for (auto& page:fGlobals) page={};
	fBound={}; // Keep fLastBoundSequence across clear, including pre-arm cancellation.
	fRetireSync=nullptr; fResult=RcsCheck::Pending;
	fPublished=fRetired=fLost=false;
	return B_OK;
}
bool RcsEngineOwner::validWindow()
{
	const auto now=fLink.clock(fLink.cookie);
	if (now<fLast || now>=fDeadline) return false;
	fLast=now;
	return fLink.exclusive(fLink.cookie,fRequest.epoch);
}

bool RcsEngineOwner::confirmWindow()
{
	return (!fLink.confirm || fLink.confirm(fLink.cookie,fRequest.epoch)) && validWindow();
}

RcsEngineOwner::Result RcsEngineOwner::start(RcsTransport link,const RcsResources& r,
	RcsVertexSource source,RcsBoTicket ticket,unsigned variant,int64_t deadline)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=Result::Idle) return Result::Busy;
	if (!link.acquire || !link.exclusive || !link.publish || !link.observe
		|| !link.release || !link.clock || !r.sync || variant>3 || deadline<=0)
		return Result::Rejected;
	const auto now=link.clock(link.cookie);
	if (now<0 || now>=deadline) return Result::Rejected;
	const auto epoch=link.acquire(link.cookie);
	if (!epoch) return Result::Busy;
	fRequest={ticket,{},epoch,variant};
	fLink=link;
	fLast=now;
	fDeadline=deadline;
	fSync=r.sync;
	if (epoch<=fLastEpoch) return fState=Result::Quarantine;
	fLastEpoch=epoch;
	// Rejection before arm permits rollback via close(). Once armed,
	// any ambiguous outcome must retain the gate, VM and pinned pages.
	if (!validWindow()
		|| fImage.stageBound(r.dma,r.policy,r.pat,variant,source,ticket,r.retained)!=B_OK
		|| !fImage.stageContext(r.profile,r.ring,r.context,r.ggtt,r.sync)
		|| !validWindow() || (link.bindStatus && (!link.bindStatus(link.cookie,epoch)
			|| !validWindow())) || !fImage.armBound(ticket,fRequest.view,fSync))
		return fState=Result::Rejected;
	if (!link.publish(link.cookie,fRequest)) return fState=Result::Quarantine;
	return fState=Result::Waiting;
}

RcsEngineOwner::Result RcsEngineOwner::poll(uint32_t (&out)[1024])
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired) return Result::Busy;
	if (fState!=Result::Waiting)
		return fState==Result::Quarantine ? fState : Result::Rejected;
	if (!validWindow()) return fState=Result::Quarantine;
	RcsObservation record{};
	const auto event=fLink.observe(fLink.cookie,record);
	if (!validWindow()) return fState=Result::Quarantine;
	if (event==RcsPoll::Pending) return Result::Waiting;
	const auto& a=record.completed;
	const auto& b=fRequest;
	if (event!=RcsPoll::Completed || a.epoch!=b.epoch || a.variant!=b.variant
		|| a.ticket.handle!=b.ticket.handle || a.ticket.serial!=b.ticket.serial
		|| a.ticket.offset!=b.ticket.offset || a.ticket.sequence!=b.ticket.sequence
		|| a.ticket.nonce!=b.ticket.nonce || a.view.root!=b.view.root
		|| a.view.batchVa!=b.view.batchVa || a.view.contextGgtt!=b.view.contextGgtt)
		return fState=Result::Quarantine;
	const auto result=fImage.retireBound(b.ticket,record.switchedAwayAndIdle,
		record.orderedWriteback,fSync);
	if (result==RcsCheck::Pending) return Result::Waiting;
	if (result==RcsCheck::PixelMismatch) return fState=Result::Mismatch;
	if (result!=RcsCheck::PixelMatch || !validWindow() || !fImage.readChecked(b.ticket,out,this))
		return fState=Result::Quarantine;
	return fState=Result::Verified;
}

bool RcsEngineOwner::close()
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState==Result::Waiting || fState==Result::Quarantine)
		return false;
	if (fState==Result::Idle) return true;
	// Do not make the gate available to BCS during partial GGTT teardown.
	if (!fLink.exclusive(fLink.cookie,fRequest.epoch)) return false;
	if (fLink.detach) {
		if (!fLink.detach(fLink.cookie,fRequest.epoch)) return false;
		fLink.detach=nullptr; // retries below cannot revisit detached mappings
	}
	if (!fLink.exclusive(fLink.cookie,fRequest.epoch) || fImage.clear()!=B_OK
		|| !fLink.release(fLink.cookie,fRequest.epoch)) return false;
	fRequest={};
	fLink={};
	fSync=nullptr;
	fState=Result::Idle;
	return true;
}
} // namespace n150_copy

// Intel Gen12.0 context format: Linux v6.6 i915/gt/intel_lrc.{c,h},
// intel_engine_regs.h and intel_execlists_submission.c. RCS0 is class 0,
// instance 0. CSB entries from the copy engine cannot prove a render draw.
namespace n150_copy {
RcsExeclist::Result RcsExeclist::submit(RcsKernelBinding b,const RcsResources& r,RcsVertexSource src,
	RcsBoTicket ticket,unsigned variant,int64_t until)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fJob.epoch) return Result::Busy;
	if (!b.bindStatus || !b.regs || !b.hwsp || !b.clock || !b.enter || !b.leave || !b.park || !b.unbind
		|| !b.acquire || !b.exclusive || !b.release || !b.refreshStatus
		|| (uintptr_t(b.regs)|uintptr_t(b.hwsp))%kGpuPage || uintptr_t(b.regs)==uintptr_t(b.hwsp)
		|| !validDmaPage(b.statusDma) || !ggttSpan(b.status) || !b.status.offset || b.status.offset%kGpuPage
		|| b.status.bytes!=kGpuPage || !ggttSpan(r.context) || !ggttSpan(r.ring)
		|| overlaps(b.status,r.context) || overlaps(b.status,r.ring)) return Result::Rejected;
	fIo=b;
	const RcsTransport link{this,
		[](void* p)->uint64_t {
			auto& q=*static_cast<RcsExeclist*>(p);
			if (q.fLost || q.fJob.epoch || q.fTag>=2046) return 0;
			const auto epoch=q.fIo.acquire(q.fIo.cookie);
			if (epoch) {
				q.fJob={};
				q.fJob.epoch=epoch;
				q.fSeen=q.fConsumed=q.fCursor=q.fEndStatus=0;
				q.fEvents[0]=q.fEvents[1]=0;
				q.fUnbound=q.fIsParked=false;
			}
			return epoch;
		},
		[](void* p,uint64_t epoch) {
			auto& q=*static_cast<RcsExeclist*>(p);
			return epoch==q.fJob.epoch && q.current();
		},
		[](void* p,const RcsDispatch& job) { return static_cast<RcsExeclist*>(p)->publish(job); },
		[](void* p,RcsObservation& o) { return static_cast<RcsExeclist*>(p)->observe(o); },
		[](void* p,uint64_t epoch) {
			auto& q=*static_cast<RcsExeclist*>(p);
			if (!q.fUnbound || q.fJob.epoch!=epoch || !q.current()
				|| !q.fIo.release(q.fIo.cookie,epoch)) return false;
			q.fJob={};
			return true;
		},
		[](void* p) {
			auto& q=*static_cast<RcsExeclist*>(p);
			return q.fIo.clock(q.fIo.cookie);
		},
		[](void* p,uint64_t epoch) { return static_cast<RcsExeclist*>(p)->detach(epoch); },
		[](void* p,uint64_t epoch) {
			auto& q=*static_cast<RcsExeclist*>(p);
			return q.fJob.epoch==epoch && q.fIsParked && q.pin([&] {
				return q.fIo.refreshStatus(q.fIo.cookie,epoch) && q.current()
					&& q.status()==RcsPoll::Completed && q.parked() && q.queue(4);
			});
		},
		[](void* p,uint64_t epoch) {
			auto& q=*static_cast<RcsExeclist*>(p);
			return q.fJob.epoch==epoch && q.current()
				&& q.fIo.bindStatus(q.fIo.cookie,epoch,q.fIo.status) && q.current();
		}};
	const auto result=fOwner.start(link,r,src,ticket,variant,until);
	if (!fJob.epoch) fIo={};
	return result;
}

RcsExeclist::Result RcsExeclist::poll(uint32_t (&pixels)[1024])
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired) return Result::Busy;
	const auto at=uintptr_t(pixels);
	const auto aliases=[&](uintptr_t base,size_t bytes) {
		return at>=base ? at-base<bytes : base-at<sizeof(pixels);
	};
	if (at>UINTPTR_MAX-(sizeof(pixels)-1) || aliases(uintptr_t(this),sizeof(*this))
		|| aliases(uintptr_t(fIo.regs),kGpuPage) || aliases(uintptr_t(fIo.hwsp),kGpuPage))
		return Result::Rejected;
	return fOwner.poll(pixels);
}

bool RcsExeclist::current() const
{
	return fJob.epoch && !fLost && fIo.exclusive(fIo.cookie,fJob.epoch);
}

bool RcsExeclist::basic() const
{
	auto* r=fIo.regs;
	const auto mode=r[0x29c/4];
	return r[0x80/4]==fIo.status.offset && mode!=UINT32_MAX && (mode&8)
		&& !r[0xb0/4] && !r[0xb8/4] && !(r[0xd0/4]&5);
}

bool RcsExeclist::idle(bool complete,bool stop) const
{
	const auto* r=fIo.regs;
	const auto mi=r[0x9c/4],status=r[0x234/4];
	constexpr uint32_t busy=(1u<<30)|(1u<<7)|(15u<<1)|(15u<<17);
	if (mi==UINT32_MAX || (mi&0x300u)!=(stop?0x300u:0x200u) || (status&busy))
		return false;
	if (complete && !(status&1)) return false;
	if ((status&(3u<<14)) && (!complete || (status&(3u<<12)) || !(status&(3u<<15))))
		return false;
	// Cold admission only. A retired draw must report the *submitted*
	// 24-byte tail, not merely two equal pointers on a foreign ring.
	if (complete) {
		uint64_t ring=fOwner.fImage.fRing.offset;
#ifdef N150_DESKTOP_IRIS
		if (fIris) ring=fIris->ring();
#endif
		return r[0x38/4]==ring && r[0x34/4]==24 && r[0x30/4]==24 && r[0x3c/4]<=1;
	}
	return !r[0x38/4] && !r[0x34/4] && !r[0x30/4] && !r[0x3c/4];
}

bool RcsExeclist::queue(unsigned words) const
{
	const auto* sq=fIo.regs+0x510/4;
	for (unsigned i=0;i<16;++i) {
		const uint32_t expected=(i==0 && words>=3) ? uint32_t(fJob.view.contextGgtt)|0x11d
			: (i==1 && words>=4) ? fTag<<5 : 0;
		if (sq[i]!=expected) return false;
	}
	return true;
}

bool RcsExeclist::window()
{
#ifdef N150_DESKTOP_IRIS
	if (fIris) return fIris->mapped();
#endif
	return fOwner.validWindow();
}

bool RcsExeclist::intact() const
{
#ifdef N150_DESKTOP_IRIS
	if (fIris) return fIris->preLoad();
#endif
	const auto& m=fOwner.fImage;
	const auto alias=[&](const DmaPage& page) {
		return page.dma==fIo.statusDma || uintptr_t(page.cpu)==uintptr_t(fIo.hwsp)
			|| uintptr_t(page.cpu)==uintptr_t(fIo.regs);
	};
	for (const auto& page:m.fPages) if (alias(page)) return false;
	for (const auto& page:m.fGlobals) if (alias(page)) return false;
	return m.fPublished && !m.fLost && !m.fRetired && m.matches(fJob.ticket)
		&& m.fPages[0].dma==fJob.view.root && fJob.view.batchVa==kRcsBase
		&& m.fContext.offset==fJob.view.contextGgtt && m.fVariant==fJob.variant
		&& validateRcsProofImage(m.fPages,m.fPat,m.fVariant,m.fSequence,m.fNonce)
		&& validateRcsContext(m.fProfile,m.fRing,m.fContext,m.fGlobals,m.fPages);
}

bool RcsExeclist::ready(unsigned words) const
{
	const auto* tail=reinterpret_cast<const volatile uint32_t*>(fIo.hwsp)+kCsbTailOffset/4;
	if (!basic() || !idle(false,false) || !queue(words) || *tail) return false;
	csbReadBarrier();
	for (unsigned i=0;i<kCsbEntries;++i)
		if (fIo.hwsp[kCsbRingOffset/8+i]!=UINT64_MAX) return false;
	csbReadBarrier();
	return !*tail && !(fIo.regs[0x3a0/4]&0xffff);
}

bool RcsExeclist::publish(const RcsDispatch& job)
{
	if (!current() || fJob.epoch!=job.epoch || fJob.ticket.sequence || fTag>=2046) return false;
	fJob=job;
	++fTag;
	// Require zero in every ELSQ word on entry. Only the two ports below
	// are ever written, and both are restored to zero after acknowledged STOP.
	const unsigned port[]{0x518,0x51c,0x510,0x514,0x550};
	const uint32_t value[]{0,0,uint32_t(job.view.contextGgtt)|0x11d,fTag<<5,1};
	for (unsigned i=0;i<5;++i) {
		if (!pin([&] {
			if (!fIo.refreshStatus(fIo.cookie,job.epoch)) return false;
#ifdef N150_DESKTOP_IRIS
			if (!fIris)
#endif
			{
				if (!fOwner.fImage.leasesHeld()) return false;
			}
			if (!window() || !intact() || !ready(i)) return false;
			// No external callback between the final local checks, the
			// UC store and posting read. Never retry a lost LOAD.
			fIo.regs[port[i]/4]=value[i];
			const auto posted=fIo.regs[0x9c/4];
			return posted!=UINT32_MAX && basic() && queue(i+1);
		}) || !window()) return false;
	}
	return true;
}

RcsPoll RcsExeclist::status()
{
	// An exclusive, reset CSB admits exactly idle->tag->idle. Read the
	// cursor twice, tolerate delayed dwords, never reinterpret a consumed
	// event or a backwards cursor as transient visibility.
	const auto* page=fIo.hwsp;
	const auto* tail=reinterpret_cast<const volatile uint32_t*>(page)+kCsbTailOffset/4;
	const unsigned n=*tail;
	if (n<fSeen || n>2) return RcsPoll::Lost;
	csbReadBarrier();
	for (unsigned i=0;i<kCsbEntries;++i)
		if (i!=1 && i!=2 && page[kCsbRingOffset/8+i]!=UINT64_MAX) return RcsPoll::Lost;
	const auto* pair=page+kCsbRingOffset/8+1;
	uint64_t words[2]{};
	for (unsigned i=0;i<n;++i) words[i]=pair[i];
	csbReadBarrier();
	const unsigned after=*tail;
	if (after<n || after>2) return RcsPoll::Lost;
	fSeen=after;
	csbReadBarrier();
	for (unsigned i=0;i<n;++i) {
		if (i<fConsumed && words[i]!=fEvents[i]) return RcsPoll::Lost;
		if (words[i]!=pair[i]) return i<fConsumed ? RcsPoll::Lost : RcsPoll::Pending;
	}
	if (after!=n) return RcsPoll::Pending;
	const uint64_t expected[2]{
		(UINT64_C(0x7ff)<<47)|(uint64_t(fTag)<<15)|1,
		(uint64_t(fTag)<<47)|(UINT64_C(0x7ff)<<15)};
	for (unsigned i=fConsumed;i<n;++i) {
		if (uint32_t(words[i])==UINT32_MAX || (words[i]>>32)==UINT32_MAX)
			return RcsPoll::Pending;
		if (words[i]!=expected[i]) return RcsPoll::Lost;
		fEvents[i]=words[i];
		++fConsumed;
	}
	return fConsumed==2 ? RcsPoll::Completed : RcsPoll::Pending;
}

bool RcsExeclist::parked() const
{
	return basic() && idle(true,true) && fEndStatus==fIo.regs[0x234/4]
		&& fCursor==(fIo.regs[0x3a0/4]&0xffff);
}

RcsPoll RcsExeclist::observe(RcsObservation& out)
{
	out={};
	RcsPoll result=RcsPoll::Lost;
	const auto sample=[&] {
		if (!fIo.refreshStatus(fIo.cookie,fJob.epoch) || !current() || !basic() || !queue(4))
			return false;
		result=status();
		if (fIsParked) return result==RcsPoll::Completed && parked();
		if (result!=RcsPoll::Completed) return result==RcsPoll::Pending;
		fCursor=fIo.regs[0x3a0/4]&0xffff;
		if (!CsbCursor::completed(fCursor) || !idle(true,false)) {
			result=RcsPoll::Pending;
			return true;
		}
		fEndStatus=fIo.regs[0x234/4];
		return true;
	};
	if (!pin(sample)) return RcsPoll::Lost;
	if (result==RcsPoll::Pending) return result;
	if (!fIsParked) {
		if (!window() || !fIo.park(fIo.cookie,fJob.epoch)) return RcsPoll::Lost;
		fIsParked=true;
		if (!pin(sample)) return RcsPoll::Lost;
	}
	out={fJob,true,true};
	return RcsPoll::Completed;
}

bool RcsExeclist::detach(uint64_t epoch)
{
	if (fJob.epoch!=epoch || !current()) return false;
	if (fJob.ticket.sequence) {
		// Once any teardown store may have reached the device, a loss
		// retains everything. A blind replay would discard the evidence.
		if (!fIsParked || !pin([&] {
			if (!fIo.refreshStatus(fIo.cookie,epoch) || !current()
				|| status()!=RcsPoll::Completed || !parked() || !queue(4)) return false;
			auto* sq=fIo.regs+0x510/4;
			for (unsigned left=4;left>2;--left) {
				sq[left-3]=0;
				if (sq[left-3] || !parked() || !queue(left-1)) return false;
			}
			return true;
		})) { fLost=true; return false; }
	}
	if (!fIo.unbind(fIo.cookie,epoch)) { fLost=true; return false; }
	fUnbound=true;
	return true;
}
}
