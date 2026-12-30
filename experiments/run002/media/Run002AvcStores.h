// SPDX-License-Identifier: MIT
#pragma once
#include "Run002AvcPrediction.h"

namespace n150_media {

// Ordered progressive decode, one distinct tile-Y NV12 and one motion
// vector object per surface for the lifetime of the pool. Object tokens
// are opaque and issued by the pool owner, never addresses or VA IDs.
// The owner pins disjoint backing storage, reserves both destination
// objects exclusively and keeps all leases through retirement.
class AvcStores {
public:
	struct Pair {
		VASurfaceID surface;
		uint64_t image,motion;
	};
	enum class Role { None,VisibleImage,VisibleMotion,ReservedImage,ReservedMotion,ZeroMotion };
	struct Lease {
		uint64_t epoch,serial,object;
		VASurfaceID surface;
		int32_t poc;
		uint32_t bytes;
		Role role;
	};
	struct Picture {
		AvcPrediction prediction;
		Pair target;
		uint64_t image[16],motion[16];
	};

	// Start only after retiring the old pool. IDs can recur after seek.
	bool start(uint64_t epoch,unsigned w,unsigned h,const Pair* pool,
		unsigned count,uint64_t zeroMotion)
	{
		if (epoch<=generation || !w || !h || (w|h)%16 || w>3840 || h>2160
			|| !pool || !count || count>maxSurfaces || !zeroMotion) return false;
		for (unsigned i=0;i<count;++i) {
			const auto& a=pool[i];
			if (!a.surface || a.surface==VA_INVALID_ID || !a.image || !a.motion
				|| a.image==a.motion || a.image==zeroMotion || a.motion==zeroMotion) return false;
			for (unsigned j=0;j<i;++j) {
				const auto& b=pool[j];
				if (a.surface==b.surface || a.image==b.image || a.motion==b.motion
					|| a.image==b.motion || a.motion==b.image) return false;
			}
		}
		generation=epoch;
		size=count;
		for (unsigned i=0;i<size;++i) pairs[i]=pool[i];
		dummy=zeroMotion;
		width=w;
		height=h;
		// Same geometry as AvcLayout, inclusive of tiled UV padding.
		imageBytes=align(align(w,128)*(align(h,32)+align(h/2,32)),4096);
		motionBytes=align(w/16*64*align(h/16,2),4096);
		return true;
	}

	// Lookup reads a retained object in a single owner snapshot. The
	// motion record has its own producer stamp. Checking just the VA
	// surface and its last image fence cannot prove this association.
	template<class Lookup> bool prepare(const AvcDpb& queue,uint64_t epoch,
		uint64_t serial,VASurfaceID target,Lookup lookup,Picture& result) const
	{
		result={};
		if (!epoch || epoch!=generation) return false;
		const auto* output=find(target);
		if (!output) return false;
		auto fetch=[&](uint64_t object,VASurfaceID id,Role role,unsigned bytes,Lease& lease) {
			return lookup(object,lease) && lease.object==object && lease.epoch==epoch
				&& lease.surface==id && lease.role==role && lease.bytes>=bytes;
		};
		auto source=[&](VASurfaceID id,AvcPrediction::Owner& owner) {
			const auto* ref=find(id);
			Lease image{},motion{};
			if (!ref || !fetch(ref->image,id,Role::VisibleImage,imageBytes,image)
				|| !fetch(ref->motion,id,Role::VisibleMotion,motionBytes,motion)
				|| image.serial!=motion.serial || image.poc!=motion.poc) return false;
			AvcDpb::Retention use{};
			if (!queue.retention(epoch,image.serial,id,use) || !use.reference || use.writer)
				return false;
			owner={epoch,image.serial,id,image.poc,true,true};
			return true;
		};
		Picture out{};
		auto& pred=out.prediction;
		AvcDpb::Retention write{};
		if (!queue.retention(epoch,serial,target,write) || !write.writer
			|| write.reference || write.presentation
			|| !AvcPrediction::prepare(queue,epoch,serial,target,source,pred)
			|| pred.width!=width || pred.height!=height) return false;
		Lease image{},motion{},zero{};
		if (!fetch(output->image,target,Role::ReservedImage,imageBytes,image)
			|| !fetch(output->motion,target,Role::ReservedMotion,motionBytes,motion)
			|| image.serial!=serial || motion.serial!=serial
			|| uint32_t(image.poc)!=pred.poc[32] || uint32_t(motion.poc)!=pred.poc[32]
			|| !fetch(dummy,0,Role::ZeroMotion,motionBytes,zero)
			|| zero.serial || zero.poc) return false;
		out.target=*output;
		unsigned first=16;
		for (unsigned i=0;i<pred.sourceCount;++i) {
			const auto slot=pred.stores[i];
			const auto* ref=find(pred.sources[i].surface);
			if (!ref || slot>=16) return false;
			out.image[slot]=ref->image;
			out.motion[slot]=ref->motion;
			if (slot<first) first=slot;
		}
		// Intel ordered decode fills holes in PIPE_BUF_ADDR with the
		// lowest valid store (destination on IDR) and DIRECTMODE with
		// a separate dummy. Neither makes a hole a valid list entry.
		for (unsigned i=0;i<16;++i) if (!(pred.used&(1u<<i))) {
			out.image[i]=first<16 ? out.image[first]:output->image;
			out.motion[i]=dummy;
		}
		result=out;
		return true;
	}

	// Pre-publication verifier for the same retained, immutable software
	// snapshot. Re-read all logical bindings instead of trusting a
	// writable result of prepare(). Neither this comparison nor a true
	// result is an authorization to execute a hardware command.
	template<class Lookup> bool verify(const AvcDpb& queue,uint64_t epoch,
		uint64_t serial,VASurfaceID target,Lookup lookup,const Picture& candidate) const
	{
		Picture expected{};
		if (!prepare(queue,epoch,serial,target,lookup,expected)) return false;
		if (candidate.target.surface!=expected.target.surface
			|| candidate.target.image!=expected.target.image
			|| candidate.target.motion!=expected.target.motion
			|| !candidate.prediction.samePreparation(expected.prediction)) return false;
		for (unsigned i=0;i<16;++i)
			if (candidate.image[i]!=expected.image[i]
				|| candidate.motion[i]!=expected.motion[i]) return false;
		return true;
	}
private:
	static constexpr unsigned maxSurfaces=64;
	static unsigned align(unsigned n,unsigned unit) { return (n+unit-1)&~(unit-1); }
	const Pair* find(VASurfaceID id) const
	{
		for (unsigned i=0;i<size;++i) if (pairs[i].surface==id) return &pairs[i];
		return nullptr;
	}
	Pair pairs[maxSurfaces]{};
	uint64_t generation=0,dummy=0;
	unsigned width=0,height=0,size=0,imageBytes=0,motionBytes=0;
};
}
