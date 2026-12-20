// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_COPY_CONTROLLER_H
#define RENKU_RUN002_NATIVE_COPY_CONTROLLER_H
#include "DmaSession.h"
#include "NativeCopyStage.h"
#include "NativeCachePolicy.h"

namespace n150_copy {
struct NativeCopyAuthority {
	void* cookie;
	// Supplies a qualified context profile, immutable whitelist and protected
	// display/GGTT ranges under the same retained device epoch.
	Preflight (*inspect)(void*,JobProof&);
	bool (*scanoutUnchanged)(void*,uint64_t); // only applied after native engine idle
};

// Lives in the actual kernel owner, not one instance per fd or request.
// The parent must acquire a DMA-domain lease and open the retained native
// MMIO aperture before prepare; this object cannot mint either authorization.
class NativeCopyController {
public:
	NativeCopyController(DmaSession,NativeGpuMmio&,NativeCachePolicy&,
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
	DmaSession fDma;
	NativeGpuMmio& fMmio;
	NativeCachePolicy& fCache;
	NativeCopyStage fStage;
	const NativeCopyAuthority fAuthority;
	bool fClear[4096]{};
	CopyJob fQueue;
};
}
#endif
