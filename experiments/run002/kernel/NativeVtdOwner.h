// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VTD_OWNER_H
#define RENKU_RUN002_NATIVE_VTD_OWNER_H
#include "NativeAmlVtd.h"
#include "NativeIdentityBackend.h"

namespace n150_copy {
// Must be furnished by a separately qualified board/boot provider; neither
// a PCI ID, ACPI exclusion, nor a GSTS snapshot proves firmware ownership.
struct NativeVtdPlatform {
	void* cookie;
	bool (*holdFirmwareAndOtherWriters)(void*,uint64_t,const DmarLayout&,const NativeScanoutInfo&);
	bool (*firmwareStillHeld)(void*,uint64_t);
	bool (*dropFirmwareAndOtherWriters)(void*,uint64_t);
};
class NativeVtdOwner {
public:
	explicit NativeVtdOwner(NativeVtdPlatform p) : fPlatform(p) {}
	NativeVtdOwner(const NativeVtdOwner&)=delete;
	NativeVtdOwner& operator=(const NativeVtdOwner&)=delete;
	NativeVtdRetention callbacks();
private:
	bool hold(uint64_t,const DmarLayout&,const NativeScanoutInfo&);
	bool live(uint64_t);
	bool drop(uint64_t);
	const NativeVtdPlatform fPlatform;
	n150_aml_vtd_info* fAml=nullptr;
	uint64_t fEpoch=0,fAmlEpoch=0;
	bool fFirmware=false,fAmlHeld=false,fPutLost=false;
};
}
#endif
