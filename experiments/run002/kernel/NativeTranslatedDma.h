// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_TRANSLATED_DMA_H
#define RENKU_RUN002_NATIVE_TRANSLATED_DMA_H
#include "NativeIdentityBackend.h"
#include "PlatformEvidence.h"
#include "NativeVtdImage.h"
#include "VtdMapPlan.h"
#include "VtdRegisterLease.h"
#include "VtdPredecessor.h"
namespace n150_copy {
// This capability is available only from a separately qualified boot
// provider. No snapshot, probe, user input, or default may grant it.
// grant() proves this is the dedicated IGD route, that retained memory
// reservations represent the prior effective mappings, and that changing
// this legacy remapper cannot interfere with other firmware/devices.
// parked() proves the requester is safe across the transition, not that
// a single register once read idle. The retained platform lifetime is
// the same lifetime checked by NativeIdentityBackend/NativeVtdOwner.
struct NativeTranslatedHandoff {
	void* cookie=nullptr;
	bool (*grant)(void*,uint64_t,const DmarLayout&,const NativeScanoutInfo&,
		DmaRange& aperture,unsigned& hostBits,uint16_t& domain)=nullptr;
	bool (*parked)(void*,uint64_t)=nullptr;
	bool (*reserved)(void*,uint64_t,DmaRange)=nullptr;
	// Both transitions are inside the GT/render forcewake lifetime.
	bool (*park)(void*,uint64_t)=nullptr;
	bool (*unpark)(void*,uint64_t)=nullptr;
	void (*record)(void*,uint64_t,n150_phase,uint64_t,uint64_t,uint32_t,uint32_t)=nullptr;
	bool complete() const { return grant && parked && reserved && park && unpark && record; }
};
class NativeTranslatedDma {
public:
	NativeTranslatedDma(NativeIdentityBackend&,NativeTranslatedHandoff);
	NativeTranslatedDma(const NativeTranslatedDma&)=delete;
	NativeTranslatedDma& operator=(const NativeTranslatedDma&)=delete;
	DmaLeaseResult acquire();
	uint64_t epoch() const;
	bool verify(uint64_t);
	CopyMemoryPolicy policy(uint64_t);
	bool release();
	DmaOwner callbacks();
private:
	static VtdRegisterIo io(NativeTranslatedDma*);
	bool hold();
	bool map(uint64_t,uint64_t&,bool writable);
	bool seal();
	bool drop();
	bool readPrior(uint64_t,uint64_t*);
	VtdOldRead priorReader();
	bool matchPrior();
	void record(n150_phase phase);
	bool buildPolicy(const NativeScanoutInfo&);
	NativeIdentityBackend& fScope; // only the common display/firmware lease
	const IdentityBackend fScopeOps;
	const NativeTranslatedHandoff fHandoff;
	VtdRegisterLease fRegisters;
	NativeVtdImage fImage;
	VtdPredecessor* fPrior=nullptr;
	uint64_t fOriginalRoot=0;
	uint64_t fCompare[512]{};
	int32_t fPriorArea=-1;
	IdentityInventory fInfo{};
	VtdMapPlan fPreserved{},fPending{};
	DmaRange fHostDenied[64]{},fAperture{};
	size_t fHostCount=0;
	unsigned fHostBits=0;
	uint16_t fDomain=0;
	uint64_t fNext=0;
	int32_t fMmio=-1;
	void* fRegistersCpu=nullptr;
	bool fParkAttempted=false;
	bool fRetained=false,fReady=false,fAttached=false,fPriorLost=false;
};
}
#endif
