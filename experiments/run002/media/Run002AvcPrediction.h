// SPDX-License-Identifier: MIT
#pragma once
#include "Run002AvcDpb.h"

namespace n150_media {

// Top and bottom fields have the same POC in this progressive subset.
// Retained frame stores keep their number (PicID remapping off). Source
// order is the pre-marking VA list. POCs, L0/L1 and the associated image
// and motion vector tables use hardware store order. No GPU addresses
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
	unsigned stores[16],used;
	unsigned width,height;
	uint32_t poc[34];
	List lists[2];
	uint32_t listCount, recordCount, sourceCount, counts, prediction;

	// Compare two independently prepared descriptors as typed fields,
	// not object representation (which may contain padding). Empty
	// reference slots and the inactive list are part of the descriptor.
	// In particular zero active lists on I still means one dummy record.
	bool samePreparation(const AvcPrediction& other) const
	{
		if (used!=other.used || width!=other.width || height!=other.height
			|| listCount!=other.listCount || recordCount!=other.recordCount
			|| sourceCount!=other.sourceCount || counts!=other.counts
			|| prediction!=other.prediction) return false;
		for (unsigned i=0;i<16;++i) {
			const auto& a=sources[i];
			const auto& b=other.sources[i];
			if (stores[i]!=other.stores[i] || a.epoch!=b.epoch || a.serial!=b.serial
				|| a.surface!=b.surface || a.poc!=b.poc
				|| a.visible!=b.visible || a.vectors!=b.vectors) return false;
		}
		for (unsigned i=0;i<34;++i)
			if (poc[i]!=other.poc[i]) return false;
		for (unsigned i=0;i<2;++i)
			for (unsigned j=0;j<10;++j)
				if (lists[i].words[j]!=other.lists[i].words[j]) return false;
		return true;
	}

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
		out.width=set.width;
		out.height=set.height;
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
			const auto store=pic.store;
			if (store>=16 || (out.used&(1u<<store))) return false;
			out.stores[i]=store;
			out.used|=1u<<store;
			out.poc[2*store]=out.poc[2*store+1]=uint32_t(pic.poc);
		}
		out.poc[32]=out.poc[33]=uint32_t(p.target.poc);
		out.listCount=p.kind==2 ? 0:p.kind+1;
		// ADL-N inherits WaDummyReference. For an I slice emit one
		// empty REF_IDX record, without activating a prediction list.
		out.recordCount=out.listCount ? out.listCount:1;
		if (!out.listCount) out.lists[0].words[0]=0x71040008;
		for (unsigned i=0;i<out.listCount;++i) {
			const unsigned slot=i ? p.l1Index:p.l0Index;
			const auto& ref=i ? p.l1:p.l0;
			if (slot>=set.count || out.sources[slot].serial!=ref.serial
				|| out.sources[slot].surface!=ref.surface || out.sources[slot].poc!=ref.poc)
				return false;
			auto* w=out.lists[i].words;
			w[0]=0x71040008;
			w[1]=i;
			w[2]=0x80808000u|(out.stores[slot]<<1);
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
