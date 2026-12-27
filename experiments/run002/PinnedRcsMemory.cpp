// SPDX-License-Identifier: MIT
#include "PinnedRcsMemory.h"
#include "MapPinnedPages.h"

namespace n150_copy {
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
	if (!mapPinnedPages(cpu,total,owner,policy,addresses)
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

bool PinnedRcsMemory::arm(RcsNativeView& out,RcsPageSync sync)
{
	out={};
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

RcsCheck PinnedRcsMemory::retire(bool idle,bool ordered,RcsPageSync sync)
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
	fPublished=fRetired=fLost=false;
	return B_OK;
}
} // namespace n150_copy
