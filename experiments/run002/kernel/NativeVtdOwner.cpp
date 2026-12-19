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
	if (!e || fEpoch || d.unitCount!=2 || d.addressBits!=39
		|| !fPlatform.holdFirmwareAndOtherWriters || !fPlatform.firmwareStillHeld
		|| !fPlatform.dropFirmwareAndOtherWriters || !s.backing.pages || s.ecam.bytes!=4096)
		return false;
	const DmaRange protectedGpu[]{s.bar0,s.bar2,s.stolen,s.ecam};
	for (unsigned i=0;i<2;++i)
		if (!drhdWindow(d.units[i].mmio,d,protectedGpu,4)) return false;
	if (get_module(RENKU_N150_AML_VTD,reinterpret_cast<module_info**>(&fAml))!=B_OK)
		return false;
	const AmlRange ranges[]{{d.units[0].mmio,4096},{d.units[1].mmio,4096},
		{s.bar0.start,s.bar0.bytes},{s.bar2.start,s.bar2.bytes},{s.ecam.start,s.ecam.bytes}};
	// The platform may need ACPI during its retain operation. Acquire its
	// hold before publishing the local AML veto; the identity proof samples
	// GSTS only after both holds are active.
	fEpoch=e;
	fFirmware=fPlatform.holdFirmwareAndOtherWriters(fPlatform.cookie,e,d,s);
	if (fFirmware) {
		fAmlEpoch=uint64_t(system_time());
		fAmlHeld=fAml->hold(fAmlEpoch,ranges,sizeof(ranges)/sizeof(ranges[0]))==B_OK;
	}
	// Partial success is still a reference for ordered cleanup, never a
	// positive claim. IdentityBackend validates live() before mapping DRHD.
	return true;
}
bool NativeVtdOwner::live(uint64_t e)
{
	return e && e==fEpoch && fAmlHeld && fFirmware && fAml->live(fAmlEpoch)
		&& fPlatform.firmwareStillHeld(fPlatform.cookie,e) && fAml->live(fAmlEpoch);
}
bool NativeVtdOwner::drop(uint64_t e)
{
	if (!e || fEpoch!=e || !fAml) return false;
	// Caller must already have retired GPU, unmapped its PTEs and dropped WB
	// pages. Unveto AML before the platform executes its restore code.
	if (fAmlHeld && fAml->drop(fAmlEpoch)!=B_OK) return false;
	fAmlHeld=false;
	if (fFirmware && !fPlatform.dropFirmwareAndOtherWriters(fPlatform.cookie,e)) return false;
	fFirmware=false;
	put_module(RENKU_N150_AML_VTD);
	fAml=nullptr; fAmlEpoch=fEpoch=0;
	return true;
}
}
