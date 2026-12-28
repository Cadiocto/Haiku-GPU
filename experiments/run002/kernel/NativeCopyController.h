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

// Only enabled by the one-shot candidate. Strings are immutable literals
// from this resident module. Do not retain JobProof, plans or mapped data.
struct PrepareDiagnostic {
	const char* reason=nullptr;
	const char* preflight="not_run";
	GgttDiscovery window{};
	WindowTrace windows{};
	BootReceipt receipt{};
	SubmissionTrace submission{};
	uint32_t coldSnapshot=0;
	ResetSamples reset{};
	GtFault gt{};
	ResetGuard ctl{};
	CsbSamples csb{};
	// Only the kernel issuer can attest the grant. Cross-check the
	// independently counted LOAD/restore before the owner can disappear.
	bool matchesGrant(const GgttOffer& o,unsigned limit,unsigned expected=1) const {
		const auto& w=windows;
		const auto& r=receipt;
		const auto& seen=w.observations[0];
		return !reason && preflight && !__builtin_strcmp(preflight,"ready")
			&& w.source && !__builtin_strcmp(w.source,"kernel")
			&& w.allocation && !__builtin_strcmp(w.allocation,"issued")
			&& w.skip && !__builtin_strcmp(w.skip,"none")
			&& w.reserve && !__builtin_strcmp(w.reserve,"held")
			&& w.pages==7 && w.allowed==1 && w.tried==1 && w.ranges==1
			&& w.selected==w.first && seen.index==w.selected
			&& window.sameObservation(seen.stats)
			&& window.consistentGrant(w.selected,w.inventory,w.eligible,w.scan)
            && !__builtin_memcmp(&w.scan,&o.scan,sizeof w.scan)
			&& o.epoch && o.serial && o.count==1 && o.index[0]==w.selected
			&& o.inventory==w.inventory && o.eligible==w.eligible
			&& o.remainingUs && o.remainingUs<=400000 && o.until>o.remainingUs
			&& (expected==1 || expected==3 || expected==4) && r.loads==expected && r.restored==7 && r.index==w.selected
			&& r.limit==limit && r.index<limit && limit<=511;
	}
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
	void bindWindowOwner(const GgttProvider* rights) { fRights=rights; }
	JobTrace observer();
	void traceBoot() { fTraceBoot=true; }
	const PrepareDiagnostic& diagnostic() const { return fDiagnostic; }
	void reject(JobRefusal,const char*,int32_t status);
	CopyJob& queue() { return fQueue; } // kernel callers only
	const CopyJob& queue() const { return fQueue; }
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
	const GgttProvider* fRights=nullptr;
	GgttPlan fChoice{};
	bool fTraceBoot=false;
	PrepareDiagnostic fDiagnostic{};
	bool fClear[4096]{};
	CopyJob fQueue;
};
}
#endif
