// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_COPY_CONTROLLER_H
#define RENKU_RUN002_NATIVE_COPY_CONTROLLER_H
#include "IdentityDmaOwner.h"
#include "NativeCopyStage.h"

namespace n150_copy {
struct NativeCopyAuthority {
	void* cookie;
	// Supplies a qualified context profile, immutable whitelist and protected
	// display/GGTT ranges under the same retained device epoch.
	Preflight (*inspect)(void*,JobProof&);
	// Engine startup includes a known idle BCS0, CSB cursor=11, and its
	// HWSP reference; failure after attempted startup requires detachment.
	bool (*startEngine)(void*,const JobProof&,const GgttPlan&);
	bool (*detachEngine)(void*,const JobProof&,const GgttPlan&);
	Retirement (*observe)(void*,const JobProof&,const GgttPlan&,const BcsLifetime::Ticket&);
	bool (*proveDrained)(void*,uint64_t);
};

// Lives in the actual kernel owner, not one instance per fd or request.
// The parent must acquire the identity lease and open the retained native
// MMIO aperture before prepare; this object cannot mint either authorization.
class NativeCopyController {
public:
	NativeCopyController(IdentityDmaOwner&,NativeGpuMmio&,
		KernelBcsContextProfile,NativeCopyAuthority);
	NativeCopyController(const NativeCopyController&)=delete;
	NativeCopyController& operator=(const NativeCopyController&)=delete;
	CopyJob& queue() { return fQueue; } // kernel callers only
private:
	static JobPlatform makePlatform(NativeCopyController*);
	static Preflight inspect(void*,JobProof&);
	static bool stage(void*,const JobProof&,const GgttPlan&,
		const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails);
	static bool restore(void*);
	static Retirement observe(void*,const JobProof&,const GgttPlan&,const BcsLifetime::Ticket&);
	static bool drained(void*,uint64_t);
	IdentityDmaOwner& fDma;
	NativeGpuMmio& fMmio;
	NativeCopyStage fStage;
	const NativeCopyAuthority fAuthority;
	JobProof fBound{};
	GgttPlan fPlan{};
	bool fEngineAttempted=false;
	CopyJob fQueue;
};
}
#endif
