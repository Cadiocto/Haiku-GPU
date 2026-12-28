// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_FRAME_ARENA_H
#define RENKU_RUN002_NATIVE_FRAME_ARENA_H
#include "FrameDmaPlan.h"
#include "FrameRing.h"
#include "NativeVtdImage.h"
#include "PinnedCopyMemory.h"

#ifdef N150_DESKTOP_SESSION
#include "DesktopFrames.h"
#ifdef N150_DESKTOP_RCS
#include "NativeRcsBacking.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisBacking.h"
#endif
#endif
#ifdef N150_DESKTOP_VCS
#include "NativeVcsBacking.h"
#endif
#endif
namespace n150_copy {
class NativeTranslatedDma;
// Private, serialized transaction. All pointers refer to the same retained
// route. Neither this record nor its image may cross the ioctl boundary.
struct FrameDomain {
	uint64_t epoch,root;
	uint16_t domain;
	VtdAw walk;
	DmaRange boot;
	const VtdMapPlan *identity,*pending;
	const VtdPredecessor* prior;
	CopyMemoryPolicy policy;
	DmaOwner owner;
	bool (*current)(void*,uint64_t);
};
struct FrameSummary {
	uint32_t version,pages,runs,slTables;
	uint64_t epoch,grantBytes;
};
// Allocate off-stack. No engine submission or root accessor. Holding the
// unsealed copy lease prevents another client from claiming this domain.
// The caller retains its route and this instance until close succeeds.
class NativeFrameArena {
public:
	NativeFrameArena()=default;
	NativeFrameArena(const NativeFrameArena&)=delete;
	NativeFrameArena& operator=(const NativeFrameArena&)=delete;
	status_t prepare(NativeTranslatedDma&,uint64_t epoch,unsigned pat,RingInput,FrameSummary&);
	status_t prepare(const FrameDomain&,unsigned pat,RingInput,FrameSummary&);
	status_t stage(uint64_t,const FrameList&,FrameKey&,RingTails&);
	bool cancel(FrameKey);
	status_t close();
private:
	status_t pin(unsigned);
	status_t build(const PinnedCopyMemory&,unsigned);
	bool current() const;
	bool combine(DmaRange,const PinnedCopyMemory&);
#ifdef N150_DESKTOP_SESSION
	friend class NativeTranslatedDma;
	bool extend(NativeTranslatedDma&,PinnedCopyMemory&,unsigned);
	area_id fShadow=-1;
	DesktopFrames fDesktop{};
#ifdef N150_DESKTOP_RCS
	NativeRcsBacking fRcs;
#ifdef N150_DESKTOP_IRIS
	friend class CandidateEngineOwner;
	NativeRcsIrisBacking fIris;
#endif
#endif
#ifdef N150_DESKTOP_VCS
	n150_media::NativeVcsBacking fVcs;
#endif
#endif
	FrameDomain fDomain{};
	PinnedCopyMemory fCopy;
	FrameRing fQueue;
	FrameDmaPlan fPlan{};
	NativeVtdImage fImage;
	area_id fAreas[3]{-1,-1,-1};
	FrameBacking fBuffers[3]{};
	FrameRun fRuns[VtdMapPlan::kCapacity]{};
	unsigned fCount=0;
	bool fUsed=false,fReady=false,fStaged=false;
};
}
#endif
