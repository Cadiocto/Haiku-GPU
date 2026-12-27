// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_GGTT_H
#define RENKU_RUN002_NATIVE_RCS_GGTT_H
#include "GgttReservation.h"
#include "PinnedRcsMemory.h"
namespace n150_copy {
// Attach only to the engine owner's exclusive native GGTT MMIO window.
// An absent GPU/PM owner cannot satisfy GgttIo::held. This class constructs
// the real PTE transaction, not RCS authority or a submit ioctl.
class NativeRcsGgtt {
public:
	NativeRcsGgtt(GgttIo,GgttSpan allowed,GgttSpan scanout,const GgttSpan*,size_t);
	NativeRcsGgtt(const NativeRcsGgtt&)=delete;
	NativeRcsGgtt& operator=(const NativeRcsGgtt&)=delete;
	RcsGgttLease callbacks();
private:
	bool install(GgttSpan,GgttSpan,const DmaPage (&)[kRcsGlobalPages],uint64_t&);
	bool check(uint64_t generation,bool revoke);
	// A second claimant must not reach the same reservation, even from
	// an MMIO callback nested inside install or a retry of restore.
	uint64_t fGeneration=0,fIssued=0;
	bool fBusy=false;
	GgttReservation fGtt;
	GgttSpan fAllowed,fScanout;
	GgttSpan fForbidden[64]{};
	size_t fCount=0;
	bool fValid=false;
};
}
#endif
