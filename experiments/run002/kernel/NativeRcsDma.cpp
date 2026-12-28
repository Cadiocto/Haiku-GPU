// SPDX-License-Identifier: MIT
#include "NativeRcsDma.h"
#include "NativeCache.h"
#include "BcsCsb.h"

namespace n150_copy {
namespace {
constexpr unsigned imagePages=kRcsVmPages+kRcsGlobalPages;
static_assert(imagePages==33 && kGpuPage==4096);
static_assert(kCsbRingOffset%8==0 && kCsbRingOffset+kCsbEntries*8<=kCsbTailOffset
	&& kCsbTailOffset+4<=kGpuPage && kColdCsbTail==0);

bool allowed(uint64_t address,AddressRestrictions r)
{
	if (!address || (address&(kGpuPage-1)) || address>r.limit-kGpuPage) return false;
	for (size_t i=0;i<r.count;++i)
		if (intersectsDmaPage(address,r.ranges[i])) return false;
	return true;
}

constexpr uint64_t initial(unsigned i)
{
	return i>=kCsbRingOffset/8 && i<kCsbRingOffset/8+kCsbEntries ? UINT64_MAX : 0;
}
}

bool NativeRcsDma::exclusive() const
{
	return fEpoch && fRoute.epoch()==fEpoch && fGuard.exclusive(fGuard.cookie,fEpoch);
}

bool NativeRcsDma::ready() const
{
	const volatile uint64_t* words=fStatus.cpu;
	for (unsigned i=0;i<kGpuPage/8;++i)
		if (words[i]!=initial(i)) return false;
	return true;
}

status_t NativeRcsDma::prepare(uint64_t epoch,RcsDmaPlan& out)
{
	out={};
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=State::Fresh) return B_BUSY;
	if (!epoch || epoch!=fRoute.epoch() || !fGuard.cookie || !fGuard.exclusive
		|| !fGuard.detached || !fOwner.seal || !fOwner.mapPinnedPageAccess) return B_BAD_VALUE;
	fEpoch=epoch;
	if (!exclusive() || !fGuard.detached(fGuard.cookie,fEpoch)) return B_NOT_ALLOWED;
	const auto policy=fRoute.policy(epoch);
	if (!validCopyMemoryPolicy(policy) || !exclusive()
		|| !fOwner.hold(fOwner.cookie)) return B_NOT_ALLOWED;
	fState=State::Cleanup;
	fHeld=true;
	const auto fail=[&](status_t error) { return unwind() ? error : B_BUSY; };
	void* cpu=nullptr;
	fArea=create_area("N150 RCS engine HWSP",&cpu,B_ANY_KERNEL_ADDRESS,kGpuPage,
		B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (fArea<0) return fail(fArea);
	physical_entry page{};
	if (!cpu || (uintptr_t(cpu)&(kGpuPage-1)) || !exclusive()
		|| get_memory_map(cpu,kGpuPage,&page,1)!=B_OK || page.size!=kGpuPage
		|| !allowed(page.address,policy.host)) return fail(B_BAD_DATA);
	fPhysical=page.address;
	fStatus.cpu=static_cast<uint64_t*>(cpu);
	// NativeTranslatedDma allows only one hold. Map this page first,
	// without sealing. Its map() also excludes predecessor table pages.
	if (!exclusive() || !fOwner.mapPinnedPageAccess(fOwner.cookie,fPhysical,fStatus.dma,true)
		|| fStatus.dma==fPhysical || !allowed(fStatus.dma,policy.device)
		|| !exclusive()) return fail(B_BAD_DATA);
	for (unsigned i=0;i<kGpuPage/8;++i) fStatus.cpu[i]=initial(i);
	if (!syncPinnedCpuPages(&fStatus,1) || !exclusive()
		|| !fGuard.detached(fGuard.cookie,epoch) || !ready()) return fail(B_BAD_DATA);
	fState=State::Prepared;
	out={{this,[](void* p){return static_cast<NativeRcsDma*>(p)->claim();},
		// Native RCS requires explicit per-page write permissions.
		[](void*,uint64_t,uint64_t& va){va=0; return false;},
		[](void* p){return static_cast<NativeRcsDma*>(p)->drop();},
		[](void* p){return static_cast<NativeRcsDma*>(p)->live();},
		[](void* p){return static_cast<NativeRcsDma*>(p)->seal();},
		[](void* p,uint64_t pa,uint64_t& va,bool writable) {
			return static_cast<NativeRcsDma*>(p)->map(pa,va,writable);
		}},policy,fStatus.cpu,fStatus.dma};
	fPlan=out;
	return B_OK;
}

bool NativeRcsDma::prepared(uint64_t epoch,const RcsDmaPlan& p)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=State::Prepared || epoch!=fEpoch || !exclusive())
		return false;
	const auto same=[](AddressRestrictions a,AddressRestrictions b) {
		return a.ranges==b.ranges && a.count==b.count && a.limit==b.limit;
	};
	const auto& a=fPlan.image;
	const auto& b=p.image;
	return p.hwsp==fStatus.cpu && p.statusDma==fStatus.dma && a.cookie==b.cookie
		&& a.hold==b.hold && a.drop==b.drop && a.stillUsable==b.stillUsable
		&& a.mapPinnedPage==b.mapPinnedPage && a.mapPinnedPageAccess==b.mapPinnedPageAccess
		&& a.seal==b.seal && same(p.policy.host,fPlan.policy.host)
		&& same(p.policy.device,fPlan.policy.device) && ready();
}

bool NativeRcsDma::claim()
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=State::Prepared || !exclusive() || !ready()) return false;
	fClaimed=true;
	fState=State::Mapping;
	return true;
}

bool NativeRcsDma::map(uint64_t pa,uint64_t& va,bool writable)
{
	va=0;
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=State::Mapping) return false;
	const bool expected=fMapped==kRcsTargetPage || fMapped==kRcsReceiptPage
		|| fMapped>kRcsVmPages;
	uint64_t device=0;
	if (fMapped>=imagePages || pa==fPhysical || expected!=writable || !exclusive()
		|| !fOwner.mapPinnedPageAccess(fOwner.cookie,pa,device,writable)
		|| device==fStatus.dma || !exclusive()) {
		fState=State::Cleanup;
		return false;
	}
	++fMapped;
	va=device;
	return true;
}

bool NativeRcsDma::seal()
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fState!=State::Mapping) return false;
	fState=State::Cleanup;
	if (fMapped!=imagePages || !exclusive() || !fGuard.detached(fGuard.cookie,fEpoch)
		|| !exclusive() || !ready() || !fOwner.seal(fOwner.cookie)
		|| !fOwner.stillUsable(fOwner.cookie) || !exclusive()
		|| !syncPinnedCpuPages(&fStatus,1) || !ready()) return false;
	fState=State::Active;
	return true;
}

bool NativeRcsDma::live()
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && fState==State::Active && exclusive()
		&& fOwner.stillUsable(fOwner.cookie);
}

bool NativeRcsDma::refreshStatus(uint64_t epoch)
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && fState==State::Active && epoch==fEpoch
		&& exclusive() && fOwner.stillUsable(fOwner.cookie)
		&& syncPinnedCpuPages(&fStatus,1) && exclusive() && fOwner.stillUsable(fOwner.cookie);
}

bool NativeRcsDma::unwind()
{
	fState=State::Cleanup;
	if (fHeld) {
		// Loss or uncertainty retains both the engine HWSP and the
		// client's image. Never release pins ahead of the remapper.
		if (!exclusive() || !fGuard.detached(fGuard.cookie,fEpoch)
			|| !exclusive() || !fOwner.drop(fOwner.cookie)) return false;
		fHeld=false;
	}
	if (fArea>=0 && delete_area(fArea)!=B_OK) return false;
	fArea=-1;
	fStatus={};
	fPlan={};
	fClaimed=false;
	fState=State::Done;
	return true;
}

bool NativeRcsDma::cancel()
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && !fClaimed
		&& (fState==State::Fresh || fState==State::Done || unwind());
}

bool NativeRcsDma::drop()
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && fClaimed && unwind();
}
}
