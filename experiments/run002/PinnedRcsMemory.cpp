// SPDX-License-Identifier: MIT
#include "PinnedRcsMemory.h"
#include "MapPinnedPages.h"

namespace n150_copy {
int32_t PinnedRcsMemory::stageBound(DmaOwner owner,const CopyMemoryPolicy& policy,
	unsigned pat,unsigned variant,RcsVertexSource source,RcsBoTicket ticket)
{
	if (fArea>=0 || fOwner.drop) return B_BUSY;
	if (!source.cookie || !source.capture || !ticket.handle || !ticket.serial || (ticket.offset&3)
		|| ticket.sequence<=fLastBoundSequence || ticket.sequence==UINT32_MAX
		|| !ticket.nonce || ticket.nonce==UINT32_MAX || pat>3 || variant>3
		|| !owner.mapPinnedPageAccess || !owner.seal) return B_BAD_VALUE;
	uint32_t words[12]{};
	if (!source.capture(source.cookie,ticket.handle,ticket.serial,ticket.offset,words)
		|| !matchesRcsVertices(words,variant)) return B_BAD_DATA;

	const auto result=stage(owner,policy,pat,variant,ticket.sequence,ticket.nonce);
	if (result!=B_OK) return result;
	// Bind only the captured words. The producer's pages and rounded tail
	// never become addressable from the private VM. Verify all other bytes
	// and every PTE again after the copy and again at arm.
	auto* vertices=reinterpret_cast<uint32_t*>(fPages[kRcsBatchPage+3].cpu);
	for (unsigned i=0;i<12;++i) vertices[i]=words[i];
	if (!validateRcsProofImage(fPages,pat,variant,ticket.sequence,ticket.nonce)
		|| !fOwner.stillUsable(fOwner.cookie)) {
		const auto cleaned=clear();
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
		const auto cleaned = clear();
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
	if (!fStaged || fPublished || fLost || !sync || fGgtt.revoke || !lease.install
		|| !lease.live || !lease.revoke || !fOwner.stillUsable(fOwner.cookie)
		|| !buildRcsContext(profile,ring,context,kRcsBase,fGlobals,fPages)
		|| !sync(fGlobals,kRcsGlobalPages) || !fOwner.stillUsable(fOwner.cookie)) return false;
	fGgtt=lease;
	fProfile=profile; fRing=ring; fContext=context;
	fContextReady=lease.install(lease.cookie,ring,context,fGlobals)
		&& lease.live(lease.cookie) && fOwner.stillUsable(fOwner.cookie);
	return fContextReady;
}

bool PinnedRcsMemory::armBound(RcsBoTicket ticket,RcsNativeView& out,RcsPageSync sync)
{
	out={};
	return matches(ticket) && armImage(out,sync);
}

bool PinnedRcsMemory::arm(RcsNativeView& out,RcsPageSync sync)
{
	out={};
	return !fBound.handle && armImage(out,sync);
}

bool PinnedRcsMemory::armImage(RcsNativeView& out,RcsPageSync sync)
{
	if (!fStaged || !fContextReady || fPublished || fLost || !sync
		|| !fGgtt.live(fGgtt.cookie) || !fOwner.stillUsable(fOwner.cookie)
		|| !sync(fPages,kRcsVmPages) || !fGgtt.live(fGgtt.cookie)
		|| !fOwner.stillUsable(fOwner.cookie) || !sync(fGlobals,kRcsGlobalPages)
		|| !fGgtt.live(fGgtt.cookie) || !fOwner.stillUsable(fOwner.cookie)) return false;
	// Sync is not command validation. Inspect the exact private mapping,
	// executable, untouched output and global image before exposing a view.
	if (!validateRcsProofImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !validateRcsContext(fProfile,fRing,fContext,fGlobals,fPages)
		|| !fGgtt.live(fGgtt.cookie)
		|| !fOwner.stillUsable(fOwner.cookie)) return false;
	fPublished=true;
	out={fPages[0].dma,kRcsBase,fContext.offset};
	return true;
}

RcsCheck PinnedRcsMemory::retireBound(RcsBoTicket ticket,bool idle,bool ordered,RcsPageSync sync)
{
	return matches(ticket) ? retireImage(idle,ordered,sync) : RcsCheck::BadInput;
}

RcsCheck PinnedRcsMemory::retire(bool idle,bool ordered,RcsPageSync sync)
{
	return fBound.handle ? RcsCheck::BadInput : retireImage(idle,ordered,sync);
}

RcsCheck PinnedRcsMemory::retireImage(bool idle,bool ordered,RcsPageSync sync)
{
	if (!fPublished || fRetired || fLost || !sync) return RcsCheck::BadInput;
	if (!fGgtt.live(fGgtt.cookie) || !fOwner.stillUsable(fOwner.cookie)) { fLost=true; return RcsCheck::BadInput; }
	if (!idle || !ordered) return RcsCheck::Pending;
	// A valid target and receipt cannot prove that the private page tree or
	// read-only commands survived the draw. Do not compare saved LRCA state.
	if (!sync(fPages,kRcsVmPages) || !fGgtt.live(fGgtt.cookie)
		|| !fOwner.stillUsable(fOwner.cookie)
		|| !validateRcsFixedImage(fPages,fPat,fVariant,fSequence,fNonce)
		|| !sync(fGlobals,1) || !fGgtt.live(fGgtt.cookie)
		|| !fOwner.stillUsable(fOwner.cookie) || !validateRcsRing(fGlobals[0])) {
		fLost=true;
		return RcsCheck::BadInput;
	}
	// Every post-sync write in this fixed batch is confined to the first
	// two qwords. An unexpected store invalidates evidence of isolation.
	const auto* receipt=reinterpret_cast<const volatile uint32_t*>(fPages[kRcsReceiptPage].cpu);
	for (unsigned i=4;i<kGpuPage/4;++i) {
		if (receipt[i]) {
			fLost=true;
			return RcsCheck::BadInput;
		}
	}
	const auto result=checkRcsProof(reinterpret_cast<const uint32_t*>(fPages[kRcsTargetPage].cpu),
		receipt,
		fVariant,fSequence,fNonce,true,true);
	if (!fGgtt.live(fGgtt.cookie) || !fOwner.stillUsable(fOwner.cookie)) { fLost=true; return RcsCheck::BadInput; }
	if (result==RcsCheck::PixelMatch || result==RcsCheck::PixelMismatch) fRetired=true;
	return result;
}

int32_t PinnedRcsMemory::clear()
{
	if (fLost || (fPublished && !fRetired)) return B_BUSY;
	fStaged=fContextReady=false;
	if (fGgtt.revoke) {
		if (!fGgtt.revoke(fGgtt.cookie)) return B_BUSY;
		fGgtt={}; fProfile={}; fRing={}; fContext={};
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
	fPublished=fRetired=fLost=false;
	return B_OK;
}
} // namespace n150_copy
