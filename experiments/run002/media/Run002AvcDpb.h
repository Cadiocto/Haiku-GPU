// SPDX-License-Identifier: MIT
// Pre-submit model for a future progressive H.264 VLD backend. No device
// entry points, no change to the low-delay IP or IDR profiles. The caller
// owns the pool and must keep the actual AVFrame references until release.
#pragma once
#include "N150AvcPresentation.h"
#include <stdint.h>
#include <va/va.h>

namespace n150_media {

class AvcDpb {
public:
	// A surface ID is reusable. Its writer is identified by (epoch,serial).
	struct Picture {
		uint64_t serial;
		int64_t pts;
		VASurfaceID surface;
		unsigned number;
		int32_t poc;
		// Stable while retained, independent of the moving VA list.
		unsigned store=16;
	};
	struct Plan {
		uint64_t epoch;
		Picture target,l0,l1;
		unsigned kind,removed;
		bool reference,modified;
		// Slots in VA ReferenceFrames BEFORE marking. No GPU addresses.
		unsigned l0Index=16,l1Index=16;
		bool implicit=false;
		unsigned weight0=0,weight1=0; // implicit bi-prediction, units of 1/64
	};
	using Output=AvcPresentation::Output;

	// A logical lifetime obligation, not a GPU fence or permission to
	// unpin hardware objects. The actual owner must also retain all its
	// renderer, decoder and client leases until their own completion.
	struct Retention {
		bool writer=false,reference=false,presentation=false;
		bool held() const { return writer || reference || presentation; }
	};

	// Query only the exact current producer of a surface. A retired
	// picture remains queryable until that surface gets a new producer.
	// A wrong epoch, reused ID, wrong serial or lost completion never
	// returns a successful, empty retention record.
	bool retention(uint64_t epoch,uint64_t serial,VASurfaceID surface,Retention& out) const
	{
		out={};
		if (!epoch || epoch!=generation || !serial || lost || !surface
			|| surface==VA_INVALID_ID) return false;
		if (pending && plan.target.surface==surface) {
			if (plan.target.serial!=serial) return false;
			out.writer=true;
			return true;
		}
		const unsigned slot=producer(surface);
		if (slot==producerCount || producers[slot].serial!=serial) return false;
		for (unsigned i=0;i<state.count;++i)
			if (state.refs[i].surface==surface && state.refs[i].serial==serial)
				out.reference=true;
		out.presentation=state.order.holds(epoch,serial,surface);
		return true;
	}

	// Only after decoder flush or teardown. A seek must invalidate all old
	// output tickets, including those sharing a PTS with the new generation.
	bool start(uint64_t epoch,unsigned limit,unsigned reorder,int64_t cutUs,
		bool allowMissingInitialDts=false)
	{
		if (pending || epoch<=generation) return false;
		next={};
		if (!next.order.start(epoch,limit,reorder,cutUs,allowMissingInitialDts)) return false;
		generation=epoch;
		capacity=limit;
		delay=reorder;
		draining=lost=false;
		producerCount=0;
		state=next;
		return true;
	}

	// Fixed-depth output for this closed-GOP fixture only. One complete
	// slice and one active picture per applicable list.
	// Call with a private snapshot, after checking SPS/PPS and pool identity.
	// There is at most one prepared writer, so dependencies cannot change
	// while the caller waits for its completion.
	bool prepare(uint64_t epoch,uint64_t serial,int64_t ptsUs,int64_t dtsUs,bool key,
		const VAPictureParameterBufferH264& p,const VASliceParameterBufferH264& s,
		const uint8_t* nal,unsigned bytes,Plan& out)
	{
		out={};
		if (!epoch || epoch!=generation || pending || lost || draining || !serial
			|| queued()>delay
			|| !nal || bytes<3 || bytes>1024*1024 || bytes!=s.slice_data_size
			|| s.slice_data_offset || s.slice_data_flag!=VA_SLICE_DATA_FLAG_ALL
			|| s.first_mb_in_slice || s.slice_type>2 || (s.slice_type==2)!=key
			|| s.num_ref_idx_l0_active_minus1 || s.num_ref_idx_l1_active_minus1)
			return false;
		const auto& seq=p.seq_fields.bits;
		const auto& pic=p.pic_fields.bits;
		const auto& target=p.CurrPic;
		if (seq.chroma_format_idc!=1 || seq.residual_colour_transform_flag
			|| seq.gaps_in_frame_num_value_allowed_flag || !seq.frame_mbs_only_flag
			|| seq.mb_adaptive_frame_field_flag || seq.pic_order_cnt_type
			|| seq.log2_max_frame_num_minus4>12 || seq.log2_max_pic_order_cnt_lsb_minus4>12
			|| pic.field_pic_flag || pic.pic_order_present_flag || pic.redundant_pic_cnt_present_flag
			|| (pic.weighted_bipred_idc!=0 && pic.weighted_bipred_idc!=2)
			|| p.bit_depth_luma_minus8 || p.bit_depth_chroma_minus8 || p.num_ref_frames!=capacity
			|| !target.picture_id || target.picture_id==VA_INVALID_ID || target.frame_idx!=p.frame_num
			|| target.TopFieldOrderCnt!=target.BottomFieldOrderCnt
			|| ((target.flags || pic.reference_pic_flag)
				&& target.flags!=VA_PICTURE_H264_SHORT_TERM_REFERENCE)
			|| (nal[0]&0x9f)!=(key?5:1) || bool(nal[0]&0x60)!=pic.reference_pic_flag
			|| (key && (!pic.reference_pic_flag || p.frame_num))
			|| (serial!=1 && (state.seq!=p.seq_fields.value
				|| state.width!=p.picture_width_in_mbs_minus1
				|| state.height!=p.picture_height_in_mbs_minus1))) return false;
		// A fresh write may not replace an unpresented picture. Outside
		// IDR it may not replace a retained reference either. An IDR reads
		// no prior references and discards the old DPB upon completion;
		// FFmpeg may already have freed such a reference for its target.
		// Actual reservation, fence and pool checks are still mandatory.
		const unsigned targetProducer=producer(target.picture_id);
		if (targetProducer<producerCount) {
			Retention old;
			if (!retention(epoch,producers[targetProducer].serial,target.picture_id,old)
				|| old.writer || old.presentation || (!key && old.reference)) return false;
		} else if (producerCount>=maxProducers) return false;
		next=state;
		if (!next.order.accepted(epoch,serial,key,ptsUs,dtsUs,target.picture_id)) return false;
		next.seq=p.seq_fields.value;
		next.width=p.picture_width_in_mbs_minus1;
		next.height=p.picture_height_in_mbs_minus1;
		if (key) next.count=0;
		const auto frameBits=4+seq.log2_max_frame_num_minus4;
		const auto pocBits=4+seq.log2_max_pic_order_cnt_lsb_minus4;
		const unsigned mask=(1u<<frameBits)-1;
		const int32_t poc=target.TopFieldOrderCnt;
		const Picture current{serial,ptsUs,target.picture_id,p.frame_num,poc};
		if (!key && (!next.count || p.frame_num!=((next.refs[0].number+1)&mask)))
			return false;
		for (unsigned i=0;i<16;++i) {
			if (i>=next.count) {
				if (!empty(p.ReferenceFrames[i])) return false;
				continue;
			}
			const auto& ref=next.refs[i];
			if (!same(ref,p.ReferenceFrames[i]) || ref.surface==current.surface
				|| ref.pts==ptsUs || ref.poc==poc || (ref.pts<ptsUs)!=(ref.poc<poc))
				return false;
		}
		if (key && ptsUs<=state.highest) return false;
		Reader bits{nal,bytes};
		const unsigned first=bits.ue(),kind=bits.ue(),pps=bits.ue();
		if (first || kind>9 || kind%5!=s.slice_type || pps>255
			|| (!key && pps!=state.pps) || bits.read(frameBits)!=p.frame_num
			|| (key && bits.ue()>65535)) return false;
		next.pps=pps;
		const unsigned low=bits.read(pocBits);
		// FFmpeg may add an epoch offset to its field POCs. Anchor it at
		// the IDR and extend the LSB against the last reference.
		const unsigned range=1u<<pocBits;
		if (key) {
			if (low || (unsigned(poc)&(range-1))) return false;
		} else {
			const int32_t prev=next.refs[0].poc;
			const unsigned last=unsigned(prev)&(range-1);
			int64_t expected=int64_t(prev)-last+low;
			if (low<last && last-low>=range/2) expected+=range;
			if (low>last && low-last>range/2) expected-=range;
			if (expected!=poc) return false;
		}

		plan={epoch,current,{},{},s.slice_type,0,bool(pic.reference_pic_flag),false};
		const bool b=s.slice_type==1;
		if ((b && !s.direct_spatial_mv_pred_flag)
			|| s.direct_spatial_mv_pred_flag!=(b ? bits.read(1):0)) return false;
		if (!key) {
			if (bits.read(1) && (bits.ue() || (b && bits.ue()))) return false;
			// P defaults to the latest short-term picture. For B with
			// references on both sides, L0 starts with the closest past
			// picture and L1 with the closest future picture.
			plan.l0=next.refs[0];
			if (b) {
				plan.l0={};
				for (unsigned i=0;i<next.count;++i) {
					const auto& ref=next.refs[i];
					if (ref.poc<poc && (!plan.l0.serial || ref.poc>plan.l0.poc)) plan.l0=ref;
					if (ref.poc>poc && (!plan.l1.serial || ref.poc<plan.l1.poc)) plan.l1=ref;
				}
				if (!plan.l0.serial || !plan.l1.serial) return false;
			}
			if (!modify(bits,mask,plan.l0) || (b && !modify(bits,mask,plan.l1))) return false;
			plan.l0Index=find(plan.l0.number);
			if (b) {
				plan.l1Index=find(plan.l1.number);
				if (plan.l0.poc>=poc || plan.l1.poc<=poc) return false;
				if (pic.weighted_bipred_idc==2) {
					// AVC 8.4.2.3.2, progressive, short term only. Both
					// POC distances are positive in this restricted case.
					const int td=distance(plan.l1.poc,plan.l0.poc);
					const int tb=distance(poc,plan.l0.poc);
					const int tx=(16384+td/2)/td;
					plan.implicit=true;
					plan.weight1=(tb*tx+32)/256;
					plan.weight0=64-plan.weight1;
				}
			}
			// Only default weights in the explicit P table.
			if (!b && pic.weighted_pred_flag && (bits.ue() || bits.ue()
				|| bits.read(1) || bits.read(1) || s.luma_log2_weight_denom
				|| s.chroma_log2_weight_denom || s.luma_weight_l0_flag
				|| s.chroma_weight_l0_flag)) return false;
		}
		for (unsigned i=0;i<32;++i) {
			if (i || key) { if (!empty(s.RefPicList0[i])) return false; }
			else if (!same(plan.l0,s.RefPicList0[0])) return false;
			if (i || !b) { if (!empty(s.RefPicList1[i])) return false; }
			else if (!same(plan.l1,s.RefPicList1[0])) return false;
		}
		if (plan.reference) {
			if (key) {
				if (bits.read(2)) return false; // no suppression or long-term IDR
			} else if (bits.read(1)) {
				// MMCO 1 removes the short-term picture with wrapped PicNum.
				for (;;) {
					const unsigned op=bits.ue();
					if (!op) break;
					if (op!=1 || !next.count) return false;
					const unsigned diff=bits.ue();
					if (diff>mask) return false;
					const int index=find((p.frame_num-diff-1)&mask);
					if (index<0) return false;
					++plan.removed;
					--next.count;
					for (unsigned i=index;i<next.count;++i) next.refs[i]=next.refs[i+1];
				}
			} else if (next.count==capacity) {
				--next.count; // sliding window, oldest short-term writer
			}
			if (next.count>=capacity || find(current.number)>=0) return false;
			// PicID remapping is off. Keep the surviving stores and give
			// the new reference the first free one. Only the next picture
			// can use this assignment, even when MMCO freed a store that
			// THIS slice still needs.
			bool occupied[16]{};
			for (unsigned i=0;i<next.count;++i) {
				const auto store=next.refs[i].store;
				if (store>=capacity || occupied[store]) return false;
				occupied[store]=true;
			}
			unsigned store=0;
			while (store<capacity && occupied[store]) ++store;
			if (store==capacity) return false;
			plan.target.store=store;
			for (unsigned i=next.count;i>0;--i) next.refs[i]=next.refs[i-1];
			next.refs[0]=plan.target;
			++next.count;
		}
		if (pic.entropy_coding_mode_flag && !key
			&& (s.cabac_init_idc>2 || bits.ue()!=s.cabac_init_idc))
			return false;
		const int qp=26+p.pic_init_qp_minus26+s.slice_qp_delta;
		if (qp<0 || qp>51 || bits.se()!=s.slice_qp_delta) return false;
		if (pic.deblocking_filter_control_present_flag) {
			if (bits.ue()!=s.disable_deblocking_filter_idc || s.disable_deblocking_filter_idc>2)
				return false;
			if (s.disable_deblocking_filter_idc!=1
				&& (s.slice_alpha_c0_offset_div2 < -6 || s.slice_alpha_c0_offset_div2>6
					|| s.slice_beta_offset_div2 < -6 || s.slice_beta_offset_div2>6
					|| bits.se()!=s.slice_alpha_c0_offset_div2 || bits.se()!=s.slice_beta_offset_div2))
				return false;
		}
		if (!bits.ok || bits.used!=s.slice_data_bit_offset) return false;
		if (pic.entropy_coding_mode_flag)
			while (bits.used%8) if (!bits.read(1)) return false;
		if (!bits.ok || (bits.at==bytes && !bits.left)) return false;
		if (ptsUs>next.highest) next.highest=ptsUs;
		out=plan;
		preparedProducer=targetProducer;
		pending=true;
		return true;
	}

	// Freeze the reference order used for THIS picture. MMCO and IDR
	// change next, but must not change the L0/L1 frame store numbers.
	// Callers cannot supply their own list or replace the prepared slice.
	struct DependencySet {
		Plan current;
		Picture refs[16];
		unsigned count,width,height;
	};
	bool dependencies(uint64_t epoch,uint64_t serial,VASurfaceID surface,DependencySet& out) const
	{
		out={};
		if (!pending || lost || draining || generation!=epoch || plan.epoch!=epoch
			|| plan.target.serial!=serial || plan.target.surface!=surface) return false;
		out.current=plan;
		out.width=16u*(next.width+1);
		out.height=16u*(next.height+1);
		if (plan.kind!=2) {
			out.count=state.count;
			for (unsigned i=0;i<state.count;++i) out.refs[i]=state.refs[i];
		}
		return true;
	}

	bool finish(uint64_t epoch,uint64_t serial,VASurfaceID surface,bool success)
	{
		if (!pending || epoch!=generation || plan.target.serial!=serial
			|| plan.target.surface!=surface) return false;
		pending=false;
		if (!success) { lost=true; return false; }
		producers[preparedProducer]={plan.target.surface,plan.target.serial};
		if (preparedProducer==producerCount) ++producerCount;
		state=next;
		return true;
	}
	bool drain(uint64_t epoch)
	{
		if (lost || pending || !state.order.drain(epoch)) return false;
		draining=true;
		return true;
	}
	Output output(uint64_t epoch,uint64_t serial,VASurfaceID surface,int64_t ptsUs)
	{
		if (lost || pending || (!draining && queued()<=delay)) return Output::Invalid;
		AvcPresentation::Picture stamp;
		return state.order.decoded(epoch,ptsUs,stamp,serial,surface);
	}
	bool complete(uint64_t epoch) const { return state.order.complete(epoch); }
	unsigned queued() const { return state.order.queued(); }
	unsigned references() const { return state.count; }

private:
	struct Reader {
		const uint8_t* data;
		unsigned bytes,at=1,used=8,left=0,zeros=0,value=0;
		bool ok=true;
		unsigned read(unsigned n)
		{
			unsigned out=0;
			while (n--) {
				if (!left) {
					if (zeros==2 && at<bytes && data[at]==3) {
						++at;
						if (at==bytes || data[at]>3) { ok=false; return 0; }
						zeros=0;
					}
					if (at>=bytes || (zeros==2 && data[at]<3)) { ok=false; return 0; }
					value=data[at++];
					zeros=value ? 0:zeros+1;
					left=8;
				}
				++used;
				out=(out<<1)|((value>>--left)&1);
			}
			return out;
		}
		unsigned ue()
		{
			unsigned n=0;
			while (ok && !read(1)) if (++n>16) { ok=false; return 0; }
			return (1u<<n)-1+read(n);
		}
		int se() { const int v=ue(); return v&1 ? (v+1)/2:-(v/2); }
	};
	static int distance(int32_t a,int32_t b)
	{
		const auto delta=int64_t(a)-b;
		return delta>127 ? 127:int(delta);
	}
	static bool same(const Picture& expected,const VAPictureH264& ref)
	{
		return ref.picture_id==expected.surface && ref.frame_idx==expected.number
			&& ref.flags==VA_PICTURE_H264_SHORT_TERM_REFERENCE
			&& ref.TopFieldOrderCnt==expected.poc && ref.BottomFieldOrderCnt==expected.poc;
	}
	static bool empty(const VAPictureH264& p)
	{
		return p.picture_id==VA_INVALID_ID && p.flags==VA_PICTURE_H264_INVALID;
	}
	int find(unsigned number) const
	{
		for (unsigned i=0;i<next.count;++i) if (next.refs[i].number==number) return i;
		return -1;
	}
	bool modify(Reader& bits,unsigned mask,Picture& ref)
	{
		if (!bits.read(1)) return true;
		const unsigned mode=bits.ue();
		if (mode>1) return false;
		const unsigned delta=bits.ue();
		if (delta>mask || bits.ue()!=3) return false;
		const int index=find((plan.target.number+(mode ? delta+1:0u-delta-1))&mask);
		if (index<0) return false;
		ref=next.refs[index];
		plan.modified=true;
		return true;
	}
	// AvcStores bounds one fixed pool to 64 objects. Keep the latest
	// successful stamp per surface, including those no longer retained,
	// to distinguish an ended obligation from an unknown identity.
	static constexpr unsigned maxProducers=64;
	struct Producer { VASurfaceID surface; uint64_t serial; };
	Producer producers[maxProducers]{};
	unsigned producerCount=0,preparedProducer=0;
	unsigned producer(VASurfaceID surface) const
	{
		for (unsigned i=0;i<producerCount;++i)
			if (producers[i].surface==surface) return i;
		return producerCount;
	}
	struct State {
		Picture refs[16]{};
		AvcPresentation order;
		int64_t highest=-1;
		unsigned seq=0,width=0,height=0,pps=0,count=0;
	} state{},next{};
	Plan plan{};
	uint64_t generation=0;
	unsigned capacity=0,delay=0;
	bool pending=false,draining=false,lost=false;
};
}
