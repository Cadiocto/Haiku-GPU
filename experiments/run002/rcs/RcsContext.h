// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_CONTEXT_H
#define RENKU_RUN002_RCS_CONTEXT_H
#include "../GgttPlan.h"
#include "RcsStage.h"
namespace n150_copy {
constexpr unsigned kRcsContextPages=16;
constexpr unsigned kRcsGlobalPages=1+kRcsContextPages; // ring, ppHWSP + context pages
struct RcsContextProfile {
	uint16_t device;
	uint16_t subsystemVendor,subsystemDevice;
	uint8_t revision;
	bool graphics120,rcs0Primary,restoreWaQualified,auxInvalidateQualified,rpcsQualified;
	uint32_t rpcs;
};
#ifdef N150_DESKTOP_IRIS
class NativeRcsIrisVm;
namespace rcs_file { struct Ticket; }
// Internal, never a user pointer or part of the ioctl ABI. Only a pinned,
// independently produced instruction object for the control shader may
// supply this reference. Its complete allocation includes the padding.
struct RcsIrisProgram {
	const uint8_t* bytes;
	uint32_t size;
};
// A slot is an index into the context engine map. Both aliases bind
// RCS0. Only the two startup submissions have a fixed order. The
// third request can be a render after shaderless compute setup, or a
// compute repeat, independently of command size and object count.
inline bool irisControlSlot(unsigned slot,uint64_t sequence)
{
	return sequence && sequence<=2046 && slot<2
		&& (sequence>2 || slot==sequence-1);
}
// Routing never admits a batch for execution. The current cold parser
// can run the initial render state and validated compute controls. Keep
// a late render (including a replayed startup batch) out of publication.
inline bool irisColdControlSlot(unsigned slot,uint64_t sequence)
{
	return irisControlSlot(slot,sequence) && (slot || sequence==1);
}
// Cold image only. No engine submission or policy admission is implied.
// An independent validator must admit the complete private command stream
// and its indirect objects before the owner can bind the snapshot.
struct RcsIrisResources {
	// Identity within one authenticated per-open VM. No pointers survive
	// release. Reusing an address does not allow a different GEM object.
	struct Image {
		uint64_t va=0;
		uint32_t handle=0,bytes=0;
		bool present() const { return va && handle && bytes; }
		bool same(const Image& b) const {
			return va==b.va && handle==b.handle && bytes==b.bytes;
		}
		template<class Job> bool matches(const Job& job,bool write) const {
			if (!present() || !job.objects || job.count!=12) return false;
			bool found=false;
			for (unsigned i=0;i<job.count;++i) {
				const auto& b=job.objects[i];
				if (b.handle!=handle && b.gpuVa!=va) continue;
				if (found || !i || b.handle!=handle || b.gpuVa!=va || b.bytes!=bytes
					|| b.writable!=write) return false;
				found=true;
			}
			return found;
		}
	};
	uint64_t aux,pool,curbe,idd,shader,table,surface,buffer;
	uint32_t triangle=0,blend=0,depth=0,shared=0;
	Image image{};
	bool same(const RcsIrisResources& r) const {
		return aux==r.aux && pool==r.pool && curbe==r.curbe && idd==r.idd
			&& shader==r.shader && table==r.table && surface==r.surface && buffer==r.buffer
			&& triangle==r.triangle && blend==r.blend && depth==r.depth && shared==r.shared
			&& image.same(r.image);
	}
};
// This record is internal and advances only after the previous submission
// was evicted, its writeback checked and the private snapshot restored.
struct RcsIrisLane {
	uint64_t fence=0;
	uint32_t bo=0,value=0;
	bool present() const { return fence && bo && value; }
};
struct RcsIrisStep {
	uint64_t generation,sequence,cookie,root,aux,scratch,fine;
	uint32_t context,vm,auxBo,scratchBo,fineBo;
	uint32_t fineSequence,programBo,targetBo;
	RcsIrisResources state;
	uint32_t seed=0,poolBo=0,surfaceBo=0,dynamicBo=0;
	bool resultXor=false;
	uint32_t reader=0,readerBo=0,sharedScene=0;
	RcsIrisResources::Image sharedImage{};
	uint64_t readerFence=0;
	// By value. No pointer into a retired snapshot may escape.
	uint32_t writer=0;
	RcsIrisLane readerCompute{},writerRender{},writerCompute{};
	// The current reader render fence/value are fine, fineBo and fineSequence
	// at the first return to the reader. All four signals must be distinct.
	bool firstPairRetired() const {
		if (sequence!=5 || !reader || !writer || reader==writer || context!=reader
			|| !sharedScene || sharedScene!=state.shared || !sharedImage.present()
			|| !sharedImage.same(state.image)
			|| fineBo!=readerBo || fine!=readerFence || fineSequence!=2
			|| !readerBo || !readerFence) return false;
		const RcsIrisLane lanes[]={{fine,fineBo,fineSequence},readerCompute,writerRender,writerCompute};
		for (unsigned i=1;i<4;++i) {
			if (!lanes[i].present() || lanes[i].value!=1) return false;
			for (unsigned j=0;j<i;++j)
				if (lanes[i].bo==lanes[j].bo || lanes[i].fence==lanes[j].fence) return false;
		}
		return true;
	}
};
class RcsIrisContext {
public:
	RcsIrisContext()=default;
	RcsIrisContext(const RcsIrisContext&)=delete;
	bool stage(const RcsContextProfile&,GgttSpan,GgttSpan,
		const DmaPage (&global)[kRcsGlobalPages],const NativeRcsIrisVm&,
		const rcs_file::Ticket&);
	bool intact(const NativeRcsIrisVm&,const rcs_file::Ticket&) const;
	// Available only after staging and a complete primary decode. Never
	// infer a shaderless command from a user-provided size or object count.
	bool validatedRoute() const {
		return irisColdControlSlot(fSlot,fSequence)
			|| (!fSlot && fResources.shared && (fSequence==3 || fSequence==5));
	}
	bool computeSetupOnly() const { return fSlot==1 && fResources.aux && !fResources.buffer; }
	bool controlStep(const NativeRcsIrisVm&,const rcs_file::Ticket&,
		const RcsIrisStep& retired,RcsIrisProgram,RcsIrisStep& next) const;
	// Never compare the GPU-owned saved context after a load.
	bool ringIntact(const NativeRcsIrisVm&,const rcs_file::Ticket&) const;
	// Only meaningful after the independent HWSP, STOP, eviction and
	// cache checks. A matching fine-fence alone cannot retire a job.
	bool fineVisible(const NativeRcsIrisVm&,const rcs_file::Ticket&) const;
private:
	friend class NativeRcsIrisBacking;
	friend class NativeRcsIrisQueue;
	bool preimage(const NativeRcsIrisVm&,const rcs_file::Ticket&) const;
	// Only the resident backing may retain a value copy at bind time.
	RcsIrisContext& operator=(const RcsIrisContext&)=default;
	bool matches(const NativeRcsIrisVm&,const rcs_file::Ticket&) const;
	const NativeRcsIrisVm* fVm=nullptr;
	RcsContextProfile fProfile{};
	RcsIrisResources fResources{};
	GgttSpan fRing{},fContext{};
	DmaPage fPages[kRcsGlobalPages]{};
	uint64_t fFineAddress=0,fBefore=0,fScratch=0;
	uint32_t fFineSequence=0,fWrites=0,fSeed=0;
	uint64_t fRevision=0,fGeneration=0,fSequence=0,fCookie=0,fRoot=0,fBatch=0;
	uint32_t fContextId=0,fVmId=0,fSlot=0,fBytes=0;
};
#endif
// Fill one ring and one context from individually held pages. PPGTT and
// global address vectors are cross-checked before any mutation. CPU-only;
// a positive profile must come from the resident owner on this 46D4.
bool buildRcsContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,uint64_t batchVa,
	const DmaPage (&global)[kRcsGlobalPages],const DmaPage (&ppgtt)[kRcsVmPages]);
// Only the ring is immutable across execution. The context contains
// hardware-owned state and must never be compared to its preimage then.
bool validateRcsRing(const DmaPage& ring);
// Exact read-only image comparison while the context is still inactive.
bool validateRcsContext(const RcsContextProfile&,GgttSpan ring,GgttSpan context,
	const DmaPage (&global)[kRcsGlobalPages],const DmaPage (&ppgtt)[kRcsVmPages]);
}
#endif
