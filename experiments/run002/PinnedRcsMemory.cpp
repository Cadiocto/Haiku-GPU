// SPDX-License-Identifier: MIT
#include "PinnedRcsMemory.h"
#include "MapPinnedPages.h"

namespace n150_copy {
bool PinnedRcsMemory::staged() const
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && fStaged;
}

int32_t PinnedRcsMemory::stageBound(DmaOwner owner,const CopyMemoryPolicy& policy,
	unsigned pat,unsigned variant,RcsVertexSource source,RcsBoTicket ticket)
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

	const auto result=stageImage(owner,policy,pat,variant,ticket.sequence,ticket.nonce);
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
	unsigned pat,unsigned variant,uint32_t sequence,uint32_t nonce)
{
	if (fArea >= 0 || fOwner.drop) return B_BUSY;
	if (pat > 3 || variant > 3 || !sequence || sequence == UINT32_MAX
		|| !nonce || nonce == UINT32_MAX || !owner.hold || !owner.drop || !owner.stillUsable
		|| !owner.mapPinnedPage || !validCopyMemoryPolicy(policy)) return B_BAD_VALUE;
	if (!owner.hold(owner.cookie)) return B_NOT_SUPPORTED;
	fOwner = owner;
	void* cpu = nullptr;
	const auto id = create_area("N150 RCS private image",&cpu,B_ANY_KERNEL_ADDRESS,
		(kRcsVmPages+kRcsGlobalPages)*kGpuPage,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	const auto fail = [&](status_t reason) {
		const auto cleaned = clearImage();
		return cleaned == B_OK ? reason : cleaned;
	};
	if (id < B_OK) return fail(id);
	fArea = id;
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
		|| !sync(fGlobals,kRcsGlobalPages) || !leasesHeld()) return false;
	// Sync is not command validation. Inspect the exact private mapping,
	// executable, untouched output and global image before exposing a view.
	if (!validateRcsProofImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !validateRcsContext(fProfile,fRing,fContext,fGlobals,fPages)
		|| !leasesHeld()) return false;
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
	const auto result=checkRcsProof(reinterpret_cast<const uint32_t*>(fPages[kRcsTargetPage].cpu),
		receipt,fVariant,fSequence,fNonce,true,true);
	return leasesHeld() ? result : RcsCheck::BadInput;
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
	bool valid=leasesHeld()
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
} // namespace n150_copy
