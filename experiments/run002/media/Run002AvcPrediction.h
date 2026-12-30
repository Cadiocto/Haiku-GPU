// SPDX-License-Identifier: MIT
#pragma once
#include "Run002AvcDpb.h"

namespace n150_media {

// Top and bottom fields have the same POC in this progressive subset.
// The two reference-list records use the pre-marking DPB order as local
// frame stores (PicID remapping off). The caller must bind surfaces and
// their collocated motion vectors in this exact order. No GPU addresses
// are accepted or generated. This is not a standalone decoder batch.
struct AvcPrediction {
	struct Owner {
		uint64_t epoch, serial;
		VASurfaceID surface;
		int32_t poc;
		bool visible, vectors;
	};
	struct List {
		uint32_t words[10];
	};
	Owner sources[16];
	uint32_t poc[34];
	List lists[2];
	uint32_t listCount, sourceCount, counts, prediction;

	// lookup reads a retired producer for a surface in the current pool.
	// A stale surface with a matching integer handle is insufficient.
	template<class Lookup> static bool prepare(const AvcDpb& queue,uint64_t epoch,
		uint64_t serial,VASurfaceID target,Lookup lookup,AvcPrediction& result)
	{
		result={};
		AvcDpb::DependencySet set{};
		if (!queue.dependencies(epoch,serial,target,set) || set.count>16) return false;
		const auto& p=set.current;
		if (p.kind>2 || (p.kind==2)!=(set.count==0)) return false;
		AvcPrediction out{};
		out.sourceCount=set.count;
		for (unsigned i=0;i<set.count;++i) {
			const auto& pic=set.refs[i];
			auto& owner=out.sources[i];
			if (!pic.serial || pic.serial>=serial || pic.surface==target
				|| !lookup(pic.surface,owner) || owner.epoch!=epoch || owner.serial!=pic.serial
				|| owner.surface!=pic.surface || owner.poc!=pic.poc
				|| !owner.visible || !owner.vectors) return false;
			for (unsigned j=0;j<i;++j)
				if (out.sources[j].surface==owner.surface || out.sources[j].serial==owner.serial)
					return false;
			out.poc[2*i]=out.poc[2*i+1]=uint32_t(pic.poc);
		}
		out.poc[32]=out.poc[33]=uint32_t(p.target.poc);
		out.listCount=p.kind==2 ? 0:p.kind+1;
		for (unsigned i=0;i<out.listCount;++i) {
			const unsigned slot=i ? p.l1Index:p.l0Index;
			const auto& ref=i ? p.l1:p.l0;
			if (slot>=set.count || out.sources[slot].serial!=ref.serial
				|| out.sources[slot].surface!=ref.surface || out.sources[slot].poc!=ref.poc)
				return false;
			auto* w=out.lists[i].words;
			w[0]=0x71040008;
			w[1]=i;
			w[2]=0x80808000u|(slot<<1);
			for (unsigned j=3;j<10;++j) w[j]=0x80808080u;
			out.counts|=1u<<(16+8*i);
		}
		if (p.kind==1) {
			if (p.l0Index==p.l1Index || p.l0.poc>=p.target.poc || p.l1.poc<=p.target.poc
				|| (p.implicit && p.weight0+p.weight1!=64)) return false;
			// Partial SLICE_STATE fields for B only. The Gen12 decode
			// path sets both default denominators to 5 for implicit or
			// unweighted B. Direct spatial prediction was checked by DPB.
			out.counts|=0x505;
			out.prediction=(1u<<29)|(p.implicit ? 2u<<30:0u);
		}
		result=out;
		return true;
	}
};
static_assert(sizeof(AvcPrediction::List)==40,"Gen12 AVC reference list size");
}
