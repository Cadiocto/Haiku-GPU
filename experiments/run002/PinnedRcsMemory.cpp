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
		kRcsVmPages*kGpuPage,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	const auto fail = [&](status_t reason) {
		const auto cleaned = clear();
		return cleaned == B_OK ? reason : cleaned;
	};
	if (id < B_OK) return fail(id);
	fArea = id;
	uint64_t addresses[kRcsVmPages]{};
	if (!mapPinnedPages(cpu,kRcsVmPages,owner,policy,addresses)
		|| !owner.stillUsable(owner.cookie)) return fail(B_BAD_DATA);
	auto& pages=fPages;
	for (unsigned i=0;i<kRcsVmPages;++i)
		pages[i] = {reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(cpu)+i*kGpuPage),addresses[i]};
	if (!stageRcsProof(pages,pat,variant,policy.device.ranges,policy.device.count,sequence,nonce)
		|| !owner.stillUsable(owner.cookie)) return fail(B_BAD_DATA);
	fVariant=variant; fSequence=sequence; fNonce=nonce;
	fStaged=true;
	return B_OK;
}

bool PinnedRcsMemory::stageContext(const RcsContextProfile& profile,GgttSpan ring,
	GgttSpan context,const DmaPage (&global)[kRcsGlobalPages],RcsPageSync sync)
{
	return fStaged && !fPublished && !fLost && sync && fOwner.stillUsable(fOwner.cookie)
		&& buildRcsContext(profile,ring,context,kRcsBase,global,fPages)
		&& sync(global,kRcsGlobalPages) && fOwner.stillUsable(fOwner.cookie);
}

bool PinnedRcsMemory::arm(RcsNativeView& out,RcsPageSync sync)
{
	if (!fStaged || fPublished || fLost || !sync || !fOwner.stillUsable(fOwner.cookie)
		|| !sync(fPages,kRcsVmPages) || !fOwner.stillUsable(fOwner.cookie)) return false;
	fPublished=true;
	out={fPages[0].dma,kRcsBase};
	return true;
}

RcsCheck PinnedRcsMemory::retire(bool idle,bool ordered,RcsPageSync sync)
{
	if (!fPublished || fRetired || fLost || !sync) return RcsCheck::BadInput;
	if (!fOwner.stillUsable(fOwner.cookie)) { fLost=true; return RcsCheck::BadInput; }
	if (!idle || !ordered) return RcsCheck::Pending;
	if (!sync(fPages+kRcsTargetPage,2) || !fOwner.stillUsable(fOwner.cookie)) {
		fLost=true;
		return RcsCheck::BadInput;
	}
	const auto result=checkRcsProof(reinterpret_cast<const uint32_t*>(fPages[kRcsTargetPage].cpu),
		reinterpret_cast<const volatile uint32_t*>(fPages[kRcsReceiptPage].cpu),
		fVariant,fSequence,fNonce,true,true);
	if (!fOwner.stillUsable(fOwner.cookie)) { fLost=true; return RcsCheck::BadInput; }
	if (result==RcsCheck::PixelMatch || result==RcsCheck::PixelMismatch) fRetired=true;
	return result;
}

int32_t PinnedRcsMemory::clear()
{
	if (fLost || (fPublished && !fRetired)) return B_BUSY;
	fStaged=false;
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
	fPublished=fRetired=fLost=false;
	return B_OK;
}
} // namespace n150_copy
