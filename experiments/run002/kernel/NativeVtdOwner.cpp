// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "NativeVtdOwner.h"
#include "ProbePolicy.h"
namespace n150_copy {
NativeVtdRetention NativeVtdOwner::callbacks()
{
	return {this,[](void* c,uint64_t e,const DmarLayout& d,const NativeScanoutInfo& s) {
		return static_cast<NativeVtdOwner*>(c)->hold(e,d,s);
	},[](void* c,uint64_t e) { return static_cast<NativeVtdOwner*>(c)->live(e); },
	[](void* c,uint64_t e) { return static_cast<NativeVtdOwner*>(c)->drop(e); }};
}
bool NativeVtdOwner::hold(uint64_t e,const DmarLayout& d,const NativeScanoutInfo& s)
{
	if (e<=fPreviousDisplay || fEpoch || fPutLost || !fClock || d.unitCount!=2 || d.addressBits!=39
		|| !fPlatform.holdFirmwareAndOtherWriters || !fPlatform.firmwareStillHeld
		|| !fPlatform.dropFirmwareAndOtherWriters || !s.backing.pages || s.ecam.bytes!=4096)
		return false;
	const DmaRange protectedGpu[]{s.bar0,s.bar2,s.stolen,s.ecam};
	for (unsigned i=0;i<2;++i)
		if (!drhdWindow(d.units[i].mmio,d,protectedGpu,4)) return false;
	if (get_module(RENKU_N150_AML_VTD,reinterpret_cast<module_info**>(&fAml))!=B_OK)
		return false;
	fEpoch=e;
	// A generation must advance past the last boot sample. In particular,
	// never publish a negative bigtime_t as a huge AML high-water mark.
	// No spin for a fresh tick. If put fails, report a retained reference
	// for ordered cleanup, with live() false and no second put.
	const auto now=system_time();
	if (!fAml || !fAml->hold || !fAml->live || !fAml->drop || now<=0
		|| uint64_t(now)<=fClock->last() || !fClock->observe(uint64_t(now)))
		return !putAml();
	const AmlRange ranges[]{{d.units[0].mmio,4096},{d.units[1].mmio,4096},
		{s.bar0.start,s.bar0.bytes},{s.bar2.start,s.bar2.bytes},{s.ecam.start,s.ecam.bytes}};
	// Block managed config/PM and AML writes for the whole platform
	// lease, including both sides of the actual DMA root exchange.
	fAmlEpoch=uint64_t(now);
	fAmlHeld=fAml->hold(fAmlEpoch,ranges,sizeof(ranges)/sizeof(ranges[0]))==B_OK;
	fFirmware=fAmlHeld && fPlatform.holdFirmwareAndOtherWriters(fPlatform.cookie,e,d,s);
	// DisplayOwnerState issues increasing leases. A stale release must
	// never become valid again under a fresh AML generation.
	if (fFirmware) fPreviousDisplay=e;
	// Partial success is still a reference for ordered cleanup, never a
	// positive claim. IdentityBackend validates live() before mapping DRHD.
	return true;
}
bool NativeVtdOwner::live(uint64_t e)
{
	return e && e==fEpoch && !fClosing && fAmlHeld && fFirmware && fAml->live(fAmlEpoch)
		&& fPlatform.firmwareStillHeld(fPlatform.cookie,e) && fAml->live(fAmlEpoch);
}
bool NativeVtdOwner::drop(uint64_t e)
{
	if (!e || fEpoch!=e || !fAml || fPutLost) return false;
	fClosing=true;
	// Caller must already have retired GPU, unmapped its PTEs and dropped WB
	// pages. The veto must outlive the exclusive platform epoch.
	if (fFirmware && (!fAmlHeld || !fAml->live(fAmlEpoch)
		|| !fPlatform.dropFirmwareAndOtherWriters(fPlatform.cookie,e))) return false;
	fFirmware=false;
	if (fAmlHeld && fAml->drop(fAmlEpoch)!=B_OK) return false;
	fAmlHeld=false;
	return putAml();
}
bool NativeVtdOwner::putAml()
{
	if (put_module(RENKU_N150_AML_VTD)!=B_OK) {
		fPutLost=true; // Never retry a reference of uncertain lifetime.
		return false;
	}
	fAml=nullptr; fAmlEpoch=fEpoch=0; fClosing=false;
	return true;
}
}
