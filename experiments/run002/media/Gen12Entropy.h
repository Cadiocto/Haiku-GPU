// SPDX-License-Identifier: MIT
#pragma once
#include "Gen12TileBatch.h"

namespace n150_tiles {

// One owner-authenticated, serialized VLD binding. The owner validates
// references against its live DPB and holds separate, pinned GPU scratch.
// Copy input() into that scratch. Only hand back cache-visible bytes from
// the matching completed job. No CPU table in this file is GPU-writable.
struct DecodeTicket {
	uint64_t owner,context,epoch,sequence;
	uint32_t target;
	bool same(const DecodeTicket& t) const
	{
		return owner==t.owner && context==t.context && epoch==t.epoch
			&& sequence==t.sequence && target==t.target;
	}
};
class EntropyBinding {
protected:
	const uint64_t owner,context,epoch;
	const bool ten;
	DecodeTicket pending{};
	uint64_t previous=0;
	bool trained=false;

	EntropyBinding(uint64_t a,uint64_t b,uint64_t e,bool depth)
		: owner(a),context(b),epoch(e),ten(depth) {}
	EntropyBinding(const EntropyBinding&)=delete;
	EntropyBinding& operator=(const EntropyBinding&)=delete;
	bool accepts(const DecodeTicket& t,bool key) const
	{
		return !pending.sequence && (trained || key) && owner && context && epoch
			&& owner==t.owner && context==t.context && epoch==t.epoch
			&& t.sequence && t.sequence==previous+1 && t.target && t.target!=VA_INVALID_ID;
	}
	bool finish(const DecodeTicket& t,bool idle,bool ok)
	{
		if (!pending.sequence || !pending.same(t) || !idle) return false;
		previous=t.sequence;
		pending={};
		trained=ok;
		return true;
	}
};

struct Av1Table { uint16_t entries[236*32]; };
struct Vp9Table {
	static constexpr unsigned inter=1667,seg=2010;
	uint8_t bytes[2048];
};
struct Gen12Defaults {
	Av1Table cdf[4];
	Vp9Table key,inter;
};

// Allocate on the heap. Each admitted target owns exactly one retained
// CDF, including a private copy of the input if no backward update ran.
// A later overwrite of the primary reference cannot alter that copy.
class Av1Cdf final : public EntropyBinding {
public:
	static constexpr unsigned noUpdate=UINT32_MAX;
	Av1Cdf(uint64_t a,uint64_t b,uint64_t e,bool depth,const Gen12Defaults& tables)
		: EntropyBinding(a,b,e,depth),defaults(tables) {}

	// ADL-N Wa_1508208842 always uses Q-context 3, independent of any
	// submitted frame, its entropy update, or its primary reference.
	const Av1Table& initializationTable() const { return defaults.cdf[3]; }

	// primarySequence comes from the owner's validated reference ticket,
	// never from a VA descriptor. Zero is required for PRIMARY_REF_NONE.
	bool begin(const DecodeTicket& t,const VADecPictureParameterBufferAV1& p,
		uint64_t primarySequence,const Gen12TileBatch& batch)
	{
		const auto& flags=p.pic_info_fields.bits;
		const bool key=flags.frame_type==0;
		const unsigned primary=p.primary_ref_frame;
		Grid grid;
		if (!accepts(t,key) || p.current_frame!=t.target || !grid.init(p,ten)
			|| batch.used!=9*grid.cols*grid.rows || batch.filter.used!=15
			|| primary>7 || ((flags.frame_type!=1 || flags.error_resilient_mode) && primary!=7)
			|| (flags.disable_cdf_update && !flags.disable_frame_end_update_cdf)) return false;
		const unsigned write=flags.disable_frame_end_update_cdf ? noUpdate:p.context_update_tile_id;
		for (unsigned i=0;i<batch.used/9;++i) {
			const auto* cmd=batch.words+i*9;
			if (cmd[0]!=0x71950004 || (cmd[1]&4095)!=i
				|| ((cmd[4]>>30)&1)!=flags.disable_cdf_update || (cmd[4]>>31)!=(i!=write))
				return false;
		}
		const auto q=p.base_qindex;
		const auto* initial=&defaults.cdf[q<=20 ? 0:q<=60 ? 1:q<=120 ? 2:3];
		if (primary==7) {
			if (primarySequence) return false;
		} else {
			const unsigned index=p.ref_frame_idx[primary];
			if (index>=8 || !primarySequence) return false;
			const auto ref=p.ref_frame_map[index];
			const unsigned id=find(ref);
			if (!ref || ref==VA_INVALID_ID || ref==t.target || id==limit || saved[id].sequence!=primarySequence) return false;
			initial=&saved[id].table;
		}
		selected=key ? 0:find(t.target);
		if (selected==limit) selected=find(0);
		if (selected==limit) return false;
		inputTable=initial;
		keyframe=key;
		update=write;
		pending=t;
		return true;
	}
	const Av1Table* input() const { return pending.sequence ? inputTable:nullptr; }
	unsigned updateTile() const { return pending.sequence ? update:noUpdate; }

	// The receipt identifies the tile that actually wrote the CDF.
	// An absent or mismatched receipt cannot promote a new table.
	bool retire(const DecodeTicket& t,bool idle,bool ok,unsigned tile,const Av1Table* result)
	{
		if (ok && (tile!=update || bool(result)!=(tile!=noUpdate) || (result && result==inputTable)))
			return false;
		if (!finish(t,idle,ok)) return false;
		if (ok) {
			if (keyframe)
				for (auto& s:saved) s.target=0;
			auto& dst=saved[selected];
			dst.target=t.target;
			dst.sequence=t.sequence;
			dst.table=result ? *result:*inputTable;
		}
		inputTable=nullptr;
		return true;
	}
private:
	static constexpr unsigned limit=RENKU_VLD_MAX_TARGETS;
	const Gen12Defaults& defaults;
	const Av1Table* inputTable=nullptr;
	struct Slot { uint32_t target; uint64_t sequence; Av1Table table; };
	Slot saved[limit]{};
	unsigned selected=0,update=noUpdate;
	bool keyframe=false;
	unsigned find(uint32_t target) const
	{
		for (unsigned i=0;i<limit;++i) if (saved[i].target==target) return i;
		return limit;
	}
};

// Gen12 HCP reads and writes one working image. Keep the four committed
// VP9 contexts separate. The segmentation probabilities have frame-stream
// lifetime and are independent of refresh_frame_context and the context ID.
class Vp9Probabilities final : public EntropyBinding {
public:
	Vp9Probabilities(uint64_t a,uint64_t b,uint64_t e,bool depth,const Gen12Defaults& tables)
		: EntropyBinding(a,b,e,depth),defaults(tables) {}

	bool begin(const DecodeTicket& t,const VADecPictureParameterBufferVP9& p,
		const Gen12TileBatch& batch)
	{
		const auto& f=p.pic_fields.bits;
		const bool key=!f.frame_type;
		// FFmpeg overwrites framectxid on intra-only pictures. The original
		// reset target for reset_frame_context=2 is absent from VA 1.22.
		if (!accepts(t,key) || batch.used!=3 || batch.words[0]!=0x73a00001
			|| batch.words[2]!=p.frame_header_length_in_bytes
			|| batch.words[1]>RENKU_VLD_MAX_BYTES-batch.words[2]
			|| !vp9(p,ten,batch.words[1]+batch.words[2])
			|| batch.filter.used!=(f.segmentation_enabled ? 64u:8u)
			|| (f.intra_only && f.reset_frame_context==2)
			|| ((key || f.intra_only) && f.frame_context_idx)
			|| (f.error_resilient_mode && (f.refresh_frame_context || !f.frame_parallel_decoding_mode))
			|| (!f.segmentation_enabled && (f.segmentation_update_map || f.segmentation_temporal_update)))
			return false;
		reset=key || f.error_resilient_mode || (f.intra_only && f.reset_frame_context==3);
		idx=f.frame_context_idx;
		intra=key || f.intra_only;
		refresh=f.refresh_frame_context;
		working=reset ? defaults.inter:contexts[idx];
		if (intra)
			memcpy(working.bytes+Vp9Table::inter,defaults.key.bytes+Vp9Table::inter,
				Vp9Table::seg-Vp9Table::inter);
		auto* seg=working.bytes+Vp9Table::seg;
		if (key || f.intra_only || f.error_resilient_mode) memset(seg,255,10);
		else memcpy(seg,segmentation,10);
		if (f.segmentation_update_map) {
			memcpy(seg,p.mb_segment_tree_probs,7);
			if (f.segmentation_temporal_update) memcpy(seg+7,p.segment_pred_probs,3);
			else memset(seg+7,255,3);
		}
		pending=t;
		return true;
	}
	const Vp9Table* input() const { return pending.sequence ? &working:nullptr; }
	bool retire(const DecodeTicket& t,bool idle,bool ok,const Vp9Table* result)
	{
		if (ok && (bool(result)!=refresh || result==&working)) return false;
		if (!finish(t,idle,ok)) return false;
		if (!ok) return true;
		if (reset) for (auto& c:contexts) c=defaults.inter;
		memcpy(segmentation,working.bytes+Vp9Table::seg,10);
		// Key/intra-only HW uses a temporary inter-mode region. Never
		// import its keyframe partition or UV probabilities into inter.
		if (refresh) memcpy(contexts[idx].bytes,result->bytes,intra ? Vp9Table::inter:Vp9Table::seg);
		return true;
	}
private:
	const Gen12Defaults& defaults;
	Vp9Table contexts[4]{},working{};
	uint8_t segmentation[10]{};
	unsigned idx=0;
	bool refresh=false,reset=false,intra=false;
};
}
