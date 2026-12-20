// SPDX-License-Identifier: MIT
// Strict read-only gate based on Intel i915 v6.6 intel_mocs.c and
// intel_gtt.c tgl_setup_private_ppat, and the ADL-N dispatch in v6.16.
// The live table can differ from Linux's init defaults. Never program it.
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeCachePolicy.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
int32_t NativeCachePolicy::open(uint64_t epoch,DmaRange bar)
{
	if (fEpoch) return B_BUSY;
	if (!epoch || !fOwner.held || !fOwner.held(fOwner.cookie,epoch)
		|| !bar.start || (bar.start&(kGen12BarBytes-1)) || bar.bytes!=kGen12BarBytes
		|| bar.start>kVaLimit-bar.bytes) return B_NOT_ALLOWED;
	fEpoch=epoch;
	const auto fail=[&](status_t r) { return close()==B_OK ? r : B_BUSY; };
	constexpr uint64_t page[]{0x4000,0xb000};
	for (unsigned i=0;i<2;++i) {
		const auto at=bar.start+page[i];
		const auto* backing=vm_lookup_page(at/4096);
		if ((backing && backing->State()!=PAGE_STATE_UNUSED) || !fOwner.held(fOwner.cookie,epoch))
			return fail(B_NOT_ALLOWED);
		fAreas[i]=map_physical_memory("n150 leased PAT/MOCS UC read-only",at,4096,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fView[i]);
		if (fAreas[i]<0) return fail(fAreas[i]);
	}
	return live(epoch) ? B_OK : fail(B_NOT_ALLOWED);
}
bool NativeCachePolicy::live(uint64_t epoch)
{
	if (!epoch || epoch!=fEpoch || fLost || !fView[0] || !fView[1]) return false;
	if (!fOwner.held(fOwner.cookie,epoch)) { fLost=fSeen; return false; }
	const auto* p=static_cast<const volatile uint32_t*>(fView[0]);
	const auto* l3=static_cast<const volatile uint32_t*>(fView[1]);
	const auto read=[&]() -> BcsCacheWords {
		return {p[3],{p[0x800/4],p[0x804/4],p[0x808/4],p[0x80c/4]},l3[0x24/4]};
	};
	const auto a=read(),b=read();
	const auto selected=fSeen ? fPat : a.select(b);
	if (!a.usable(selected) || !b.usable(selected) || !fOwner.held(fOwner.cookie,epoch)) {
		fLost=fSeen;
		return false;
	}
	fPat=selected; fSeen=true;
	return true;
}
bool NativeCachePolicy::privatePat(uint64_t epoch,unsigned& index)
{
	if (!live(epoch)) return false;
	index=fPat;
	return true;
}
int32_t NativeCachePolicy::close()
{
	if (fLost) return B_BUSY;
	for (unsigned i=2;i>0;--i) {
		const auto slot=i-1;
		if (fAreas[slot]>=0 && delete_area(fAreas[slot])!=B_OK) return B_BUSY;
		fAreas[slot]=-1; fView[slot]=nullptr;
	}
	fEpoch=0; fPat=kInvalidBcsPat; fSeen=false;
	return B_OK;
}
}
