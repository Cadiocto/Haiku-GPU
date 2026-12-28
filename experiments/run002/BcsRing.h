// SPDX-License-Identifier: MIT
// Ordered Gen12 polling sequence adapted from N100 RequestImage.h and
// CopyRequestImage.h at 9fc9d65eaf65a80269180189d299a726644b8571.
// Copyright © 2014, 2016, 2003-2018, 2019 Intel Corporation.
// Native integration Copyright (c) 2026 chevydan6.
// Retained notices: LICENSE.intel, LICENSE.reference and LICENSE.bcs.
#ifndef RENKU_N150_BCS_RING_H
#define RENKU_N150_BCS_RING_H
#include "PrivatePpgtt.h"

namespace n150_copy {
// MI_SEMAPHORE_WAIT_TOKEN checks this GGTT word for zero before the
// normal tail. No preemption producer is allowed in the one-shot owner.
constexpr unsigned kBcsPreemptOffset=0xc8;
struct RingInput {
	// All are exclusive, lease-checked GGTT offsets, not DMA addresses.
	uint64_t ring, hwsp, evidence, context;
	uint32_t sequence, nonce;
};
struct RingTails {
	uint32_t normal, workaround;
};
constexpr size_t kRingWords = 40;
constexpr size_t kNormalWords = 38;
constexpr size_t kPairExtraWords = 14;
constexpr uint32_t kBcsMaxTag = 2046;
constexpr uint32_t kPoison = 0x5a5a5a5a;

// Emit the copy plus an ordered polling breadcrumb. No executable context is
// built here; only the hardware owner can write a tail or publish a descriptor.
// Only usable with the proven MOCS3 profile and exact BCS0/CCTL register base.
// A command completion breadcrumb alone never implies idle or safe reuse.
inline bool packBcsRing(RingInput in, uint32_t* words, size_t capacity,
	RingTails& tails,Pattern pattern={})
{
	const size_t count=kRingWords+(pattern.paired ? kPairExtraWords : 0);
	if (!words || capacity < count || !in.sequence || !in.nonce
		|| in.sequence == kPoison || in.nonce == kPoison || ~in.nonce == kPoison)
		return false;
	const uint64_t address[] = {in.ring, in.hwsp, in.evidence, in.context};
	const uint64_t bytes[] = {4096, 4096, 4096, 16384};
	for (unsigned i = 0; i < 4; i++) {
		if (!address[i] || (address[i] & 4095)
			|| address[i] > (UINT64_C(1) << 32) - bytes[i])
			return false;
		for (unsigned j = 0; j < i; j++)
			if (address[i] < address[j] + bytes[j]
				&& address[j] < address[i] + bytes[i])
				return false;
	}
	uint32_t image[kRingWords+kPairExtraWords] = {
		0x10400002, uint32_t(in.evidence), 0, in.nonce,
		0x10400002, uint32_t(in.evidence + 4), 0, ~in.nonce,
		// MI_NOOP immediately before MI_LOAD_REGISTER_IMM (i915
		// intel_gpu_commands.h). Consume the former pre-flush padding.
		0, 0x11000001, 0x22204, 0x606,
	};
	const bool blt=pattern.paired
		? pattern.nativeSolid && !pattern.solid
			&& packLinearCopy({kCopySource,kGuard,kPairedBytes,kPairedBytes/4,1},
				{kCopyDestination,kGuard,kPairedBytes,kPairedBytes/4,1},image+12,10)
		: pattern.solid && pattern.nativeSolid
		? packColor(kCopyDestination,pattern.pixel,image+12,10)
		: packCopy(kCopySource,kCopyDestination,image+12,10);
	if (!blt) return false;
	if (pattern.paired) {
		// MI_FLUSH_DW separates BLT packets, then the ordinary ordered
		// completion certificate follows both operations. No ring reload.
		image[22]=0x13000002;
		if (!packLinearColor({kCopyDestination,kFillOffset,kPairedBytes,kPairedBytes/4,1},
			pattern.pixel,image+26,10)) return false;
	}
	const size_t finishAt=22+(pattern.paired ? kPairExtraWords : 0);
	const uint32_t finish[] = {
		0x13000002, 0, 0, 0,
		0x13004002, uint32_t(in.hwsp + 0x100) | 4, 0, in.sequence,
		0, 0x04000001, 0x02800000, 0x0e40c003, 0,
		uint32_t(in.hwsp + kBcsPreemptOffset), 0, 0, 0x02800000, 0
	};
	static_assert(sizeof(finish) / sizeof(finish[0]) + 22 == kRingWords);
	for (unsigned i = 0; i < sizeof(finish) / sizeof(finish[0]); i++)
		image[finishAt + i] = finish[i];
	for (unsigned i = 0; i < count; i++)
		words[i] = image[i];
	tails = {uint32_t((count-2) * 4), uint32_t(count * 4)};
	return true;
}

// Parameterized fixed-format offscreen BLT. The request supplies bounded
// geometry only; both backing allocations remain private kernel PPGTT objects.
// This encodes commands, but does not publish a ring tail or alter ownership.
inline bool packBcsRing(RingInput in,uint32_t* words,size_t capacity,
	RingTails& tails,const BltRequest& request)
{
	if (!words || capacity<kRingWords || !validBltRequest(request)
		|| !in.sequence || !in.nonce || in.sequence==kPoison
		|| in.nonce==kPoison || ~in.nonce==kPoison)
		return false;
	const uint64_t address[]={in.ring,in.hwsp,in.evidence,in.context};
	const uint64_t bytes[]={4096,4096,4096,16384};
	for(unsigned i=0;i<4;++i) {
		if(!address[i] || (address[i]&4095)
			|| address[i]>(UINT64_C(1)<<32)-bytes[i]) return false;
		for(unsigned j=0;j<i;++j)
			if(address[i]<address[j]+bytes[j] && address[j]<address[i]+bytes[i])
				return false;
	}
	uint32_t image[kRingWords]{};
	image[0]=0x10400002; image[1]=uint32_t(in.evidence);
	image[2]=0; image[3]=in.nonce;
	image[4]=0x10400002; image[5]=uint32_t(in.evidence+4);
	image[6]=0; image[7]=~in.nonce;
	image[8]=0; image[9]=0x11000001; image[10]=0x22204; image[11]=0x606;
	const LinearRect destination{kCopyDestination,request.destinationOffset,
		request.destinationPitch,request.width,request.height};
	const bool encoded=request.operation==uint32_t(BltOperation::Copy)
		? packLinearCopy({kCopySource,request.sourceOffset,request.sourcePitch,
			request.width,request.height},destination,image+12,10)
		: packLinearColor(destination,request.color,image+12,10);
	if(!encoded) return false;
	const uint32_t finish[]={
		0x13000002,0,0,0,
		0x13004002,uint32_t(in.hwsp+0x100)|4,0,in.sequence,
		0,0x04000001,0x02800000,0x0e40c003,0,
		uint32_t(in.hwsp+kBcsPreemptOffset),0,0,0x02800000,0
	};
	static_assert(sizeof(finish)/sizeof(finish[0])+22==kRingWords);
	for(unsigned i=0;i<sizeof(finish)/sizeof(finish[0]);++i)
		image[22+i]=finish[i];
	for(unsigned i=0;i<kRingWords;++i) words[i]=image[i];
	tails={uint32_t((kRingWords-2)*4),uint32_t(kRingWords*4)};
	return true;
}

// One nonce, one SQ publication and one ordered breadcrumb for 2..16 BLTs.
// Use exactly the inter-packet MI_FLUSH_DW of the qualified paired profile.
inline bool packBcsRing(RingInput in,uint32_t* words,size_t capacity,
	RingTails& tails,const BltBatch& batch)
{
	static_assert(kRingWords+(kMaxBltBatch-1)*kPairExtraWords<=kGpuPage/4);
	if (!words || !validBltRequest(batch)) return false;
	const size_t count=kRingWords+(batch.count-1)*kPairExtraWords;
	if (capacity<count) return false;
	uint32_t packet[kRingWords];
	RingTails unused{};
	for (unsigned i=0;i<batch.count;++i) {
		if (!packBcsRing(in,packet,kRingWords,unused,batch.jobs[i])) return false;
		const size_t offset=i*kPairExtraWords;
		const size_t start=i ? 12 : 0;
		const size_t end=i+1==batch.count ? kRingWords : 26;
		for (size_t j=start;j<end;++j) words[offset+j]=packet[j];
	}
	tails={uint32_t((count-2)*4),uint32_t(count*4)};
	return true;
}

// The device owner must serialize calls under its own mutex. Completion and
// clearing a wedged context must be observed by trusted kernel code.
class BcsLifetime {
public:
	BcsLifetime() = default;
	BcsLifetime(const BcsLifetime&) = delete;
	BcsLifetime& operator=(const BcsLifetime&) = delete;
	enum State { Idle, Prepared, Published, Quarantined };
	struct Ticket {
		uint64_t generation;
		uint32_t sequence, tag;
		uint32_t series=1;
	};
	static constexpr uint32_t nonceFor(uint32_t sequence) {
		return sequence * UINT32_C(0x9e3779b9);
	}
	// The sequence and its two ordered evidence words must all differ
	// from the staging poison. Never cancel a tag merely to skip a hole.
	static uint32_t nextSequence(uint32_t previous) {
		while (previous!=UINT32_MAX) {
			++previous;
			const uint32_t nonce=nonceFor(previous);
			if (previous!=kPoison && nonce!=kPoison && ~nonce!=kPoison)
				return previous;
		}
		return 0;
	}
	enum class PrepareStatus { Ready, Busy, Exhausted };
	State state() const { return fState; }
	PrepareStatus prepareChecked(Ticket& ticket)
	{
		if (fState != Idle || fRenewing)
			return PrepareStatus::Busy;
		const uint32_t next=nextSequence(uint32_t(fGeneration));
		if (fTag >= kBcsMaxTag || !next)
			return PrepareStatus::Exhausted;
		fGeneration=next;
		++fTag;
		fState = Prepared;
		ticket = {fGeneration, next, fTag, fSeries};
		return PrepareStatus::Ready;
	}
	bool prepare(Ticket& ticket) { return prepareChecked(ticket) == PrepareStatus::Ready; }

	// The serialized device owner must prove no old references, descriptors
	// or queued completion records remain while rechecking its live lease.
	// The breadcrumb and generation never wrap or reset with the tag.
	bool renewTags(void* owner, bool (*proveDrained)(void*, uint64_t))
	{
		if (fState != Idle || fTag != kBcsMaxTag || fGeneration >= UINT32_MAX
			|| fSeries==UINT32_MAX || fRenewing || !proveDrained)
			return false;
		fRenewing=true;
		const bool drained=proveDrained(owner,fGeneration);
		fRenewing=false;
		if (!drained) return false;
		++fSeries;
		fTag = 0;
		return true;
	}
	bool cancelBeforePublish(Ticket t) { return transition(t, Prepared, Idle); }
	bool publish(Ticket t) { return transition(t, Prepared, Published); }
	// Only the matching live transaction can be withdrawn, before an
	// uncertain publication ever enters quarantine. Consume its ticket.
	bool withdraw(Ticket t,void* cookie,bool (*proveNoLoad)(void*)) {
		return fState==Published && t.series==fSeries && t.generation==fGeneration
			&& t.sequence==uint32_t(fGeneration) && t.tag==fTag
			&& proveNoLoad && proveNoLoad(cookie) && transition(t,Published,Idle);
	}
	bool timeout(Ticket t) { return transition(t, Published, Quarantined); }
	bool retire(Ticket t, bool switchedAway, bool idle, bool cpuVisible, bool noFault)
	{
		return switchedAway && idle && cpuVisible && noFault
			&& transition(t, Published, Idle);
	}
	// Deliberately no release or recovery method in Quarantined. Reinitializing
	// this object cannot invalidate a live GPU context.
private:
	bool transition(Ticket t, State before, State after)
	{
		if (fState != before || t.series != fSeries || t.generation != fGeneration
			|| t.sequence != uint32_t(fGeneration) || t.tag != fTag)
			return false;
		fState = after;
		return true;
	}
	State fState = Idle;
	uint64_t fGeneration = 0;
	uint32_t fTag = 0, fSeries = 1;
	bool fRenewing=false;
};
} // namespace n150_copy
#endif
