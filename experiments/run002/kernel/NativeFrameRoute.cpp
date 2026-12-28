// SPDX-License-Identifier: MIT
#include "NativeTranslatedDma.h"
#include "NativeFrameArena.h"
namespace n150_copy {
status_t NativeFrameArena::prepare(NativeTranslatedDma& d,uint64_t epoch,
	unsigned pat,RingInput in,FrameSummary& summary)
{
	summary={};
	if (!epoch || epoch!=d.epoch() || d.fAttached || !d.fPrior
		|| d.fRegisters.state()!=VtdRegisterLease::Armed) return B_NOT_ALLOWED;
	const auto valid=[](void* cookie,uint64_t e) {
		auto& r=*static_cast<NativeTranslatedDma*>(cookie);
		return r.epoch()==e && r.fRegisters.state()==VtdRegisterLease::Armed
			&& r.guarded(false,[&] { return r.workAllowed() && r.verify(e)
				&& r.fScope.scanoutStillHeld(e) && r.matchPrior(); });
	};
	if (!valid(&d,epoch)) return B_NOT_ALLOWED;
	const FrameDomain view{epoch,d.fOriginalRoot,d.fDomain,d.fRegisters.selectedWalk(),
		d.fAperture,&d.fPreserved,&d.fPending,d.fPrior,d.policy(epoch),d.callbacks(),valid};
	return prepare(view,pat,in,summary);
}
}
