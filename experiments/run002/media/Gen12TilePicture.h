// SPDX-License-Identifier: MIT
// Intel media-driver 24.4.4 Gen12 decode commands. Deliberately separate
// from a batch writer. No pipe buffer addresses, execution or capability.
#pragma once
#include "Gen12Entropy.h"

namespace n150_tiles {
struct Gen12TilePicture {
	// Equal-size reference pictures in one validated decoding context.
	struct Previous { bool key,intra,shown; };
	struct Reference { uint32_t target; uint64_t sequence; uint8_t hint; };
	Reference ref[7]{};
	unsigned refs=0;
	uint32_t picture[51]{},segments[8][4]{};
	unsigned pictureWords=0,segmentCount=0;

	bool hcp(const VADecPictureParameterBufferVP9& p,Previous last)
	{
		pictureWords=segmentCount=0;
		const auto& f=p.pic_fields.bits;
		const bool inter=f.frame_type && !f.intra_only;
		if (refs!=(inter ? 3u:0u) || (inter && f.mcomp_filter_type>4)
			|| (f.segmentation_temporal_update && !f.segmentation_update_map)) return false;
		for (auto r:p.va_reserved) if (r) return false;
		// Only the first 12 words of HCP_VP9_PIC_STATE are decode fields.
		auto* a=picture;
		memset(a,0,sizeof(picture));
		a[0]=0x73b0000a;
		a[1]=(((p.frame_width+7u)&~7u)-1)|((((p.frame_height+7u)&~7u)-1)<<16);
		const bool adapt=!f.error_resilient_mode && !f.frame_parallel_decoding_mode;
		const bool output=f.segmentation_enabled && f.segmentation_update_map;
		const bool input=!inter || f.error_resilient_mode
			|| (f.segmentation_enabled && (!output || f.segmentation_temporal_update));
		a[2]=f.frame_type|(adapt<<1)|(f.intra_only<<2)|(f.refresh_frame_context<<14)
			|(f.error_resilient_mode<<15)|(f.frame_parallel_decoding_mode<<16)
			|(p.filter_level<<17)|(p.sharpness_level<<23)|(f.segmentation_enabled<<26)
			|(output<<27)|(f.lossless_flag<<29)|(uint32_t(output)<<30)|(uint32_t(input)<<31);
		if (inter) {
			const bool usePrevious=!f.error_resilient_mode && !last.key && !last.intra && last.shown;
			a[2]|=(f.allow_high_precision_mv<<3)|(f.mcomp_filter_type<<4)
				|(f.last_ref_frame_sign_bias<<7)|(f.golden_ref_frame_sign_bias<<8)
				|(f.alt_ref_frame_sign_bias<<9)|(usePrevious<<10)|(!last.key<<13)
				|((output && f.segmentation_temporal_update)<<28);
			for (unsigned i=0;i<3;++i) {
				a[4+i]=0x40004000; // Q14 unit scale, width and height from BIND
				a[7+i]=(p.frame_width-1u)|((p.frame_height-1u)<<16);
			}
		}
		a[3]=p.log2_tile_columns|(p.log2_tile_rows<<8)|((p.bit_depth-8u)<<24)
			|(uint32_t(p.profile)<<28);
		a[10]=p.frame_header_length_in_bytes|(uint32_t(p.first_partition_size)<<16);
		a[11]=2; // Intel decoder constructor MotionCompScalingEnableBit
		pictureWords=12;
		return true;
	}

	bool avp(const VADecPictureParameterBufferAV1& p)
	{
		pictureWords=segmentCount=0;
		const auto& s=p.seq_info_fields.fields;
		const auto& f=p.pic_info_fields.bits;
		const auto& m=p.mode_control_fields.bits;
		const auto& lr=p.loop_restoration_fields.bits;
		const auto& seg=p.seg_info.segment_info_fields.bits;
		const bool inter=f.frame_type==1;
		// No inherited segment maps, compound/skip-mode selection, IntraBC,
		// global warp, film-grain, super-resolution or spatial rescaling.
		if (refs!=(inter ? 7u:0u) || f.frame_type>1 || f.reserved || s.reserved
			|| f.allow_intrabc || m.reference_select || m.skip_mode_present
			|| p.interp_filter>4 || p.primary_ref_frame>7 || seg.reserved
			|| (seg.enabled && (!seg.update_map || !seg.update_data || seg.temporal_update))
			|| (s.enable_order_hint && (p.order_hint_bits_minus_1>7
				|| p.order_hint>=(2u<<p.order_hint_bits_minus_1)))
			|| (!s.enable_order_hint && p.order_hint) || p.qmatrix_fields.bits.reserved)
			return false;
		for (auto r:p.va_reserved) if (r) return false;
		const int q[]={p.y_dc_delta_q,p.u_dc_delta_q,p.u_ac_delta_q,p.v_dc_delta_q,p.v_ac_delta_q};
		bool zero=true;
		for (int v:q) {
			if (v< -64 || v>63) return false;
			if (v) zero=false;
		}
		const unsigned count=seg.enabled ? 8:1;
		unsigned active=0,preSkip=0;
		bool lossless=true;
		for (unsigned i=0;i<count;++i) {
			const unsigned mask=seg.enabled ? p.seg_info.feature_mask[i]:0;
			if (mask) active=i;
			if (mask&0xe0) preSkip=1;
			int v[8]{};
			for (unsigned k=0;k<8;++k) if (mask&(1u<<k)) {
				v[k]=p.seg_info.feature_data[i][k];
				const int bound=k==0 ? 255:k<5 ? 63:k==5 ? 7:1;
				if (v[k]>bound || v[k]<(k<5 ? -bound:0)) return false;
			}
			const bool segmentLossless=zero && p.base_qindex+v[0]<=0;
			lossless&=segmentLossless;
			const auto& qm=p.qmatrix_fields.bits;
			const unsigned levels=segmentLossless || !qm.using_qmatrix ? 0xfff:
				qm.qm_y|(qm.qm_u<<4)|(qm.qm_v<<8);
			auto* b=segments[i];
			b[0]=0x71b20002;
			b[1]=i;
			b[2]=mask|((uint32_t(v[0])&511)<<8)|(v[6]<<17)|(v[7]<<18)
				|(segmentLossless<<19)|(levels<<20);
			b[3]=uint32_t(v[5])<<28;
			for (unsigned k=0;k<4;++k) b[3]|=(uint32_t(v[k+1])&127)<<(k*7);
		}
		auto* a=picture;
		memset(a,0,sizeof(picture));
		a[0]=0x71b00031;
		a[1]=p.frame_width_minus1|(uint32_t(p.frame_height_minus1)<<16);
		a[2]=1|(p.bit_depth_idx<<3)|(s.use_128x128_superblock<<7)|(s.enable_order_hint<<9)
			|((s.enable_order_hint ? p.order_hint_bits_minus_1:0)<<10)
			|(s.enable_filter_intra<<16)|(s.enable_intra_edge_filter<<17)
			|(s.enable_dual_filter<<18)|(s.enable_interintra_compound<<19)
			|(s.enable_masked_compound<<20)|(s.enable_jnt_comp<<21);
		const bool restore=lr.yframe_restoration_type || lr.cbframe_restoration_type || lr.crframe_restoration_type;
		a[3]=f.allow_screen_content_tools|(f.force_integer_mv<<1)|(f.allow_warped_motion<<2)
			|((!lossless && s.enable_cdef)<<4)|(restore<<6)|(f.frame_type<<16)|(!inter<<19)
			|(f.error_resilient_mode<<22)|(uint32_t(p.primary_ref_frame)<<28);
		a[4]=(seg.enabled ? 3u|(1u<<13):0)|(preSkip<<3)|(active<<4)
			|(m.delta_q_present_flag<<7)|(m.log2_delta_q_res<<8)|(lossless<<10)
			|(p.base_qindex<<16)|((uint32_t(q[0])&127)<<24);
		for (unsigned k=0;k<4;++k) a[5]|=(uint32_t(q[k+1])&127)<<(8*k);
		a[6]=f.allow_high_precision_mv|(p.interp_filter<<2)|(f.is_motion_mode_switchable<<6)
			|(f.use_ref_frame_mvs<<7)|(p.order_hint<<16);
		a[7]=m.reduced_tx_set_used|(m.tx_mode<<1);
		a[30]=0x76543210; // LAST through ALTREF are resolved surface roles 1..7
		a[47]=p.order_hint;
		for (unsigned i=0;i<7;++i) {
			const auto& wm=p.wm[i];
			// A wire value outside a C++ enum's range is not safe to load.
			uint32_t type;
			static_assert(sizeof(type)==sizeof(wm.wmtype));
			memcpy(&type,&wm.wmtype,sizeof(type));
			if (type || wm.invalid>1) return false;
			a[8]|=uint32_t(wm.invalid)<<(25+i);
			// Identity has diagonal entries 1<<16. Their low 16 bits
			// are zero as required in the packed projection coefficients.
			for (unsigned j=0;j<6;++j) if (wm.wmmat[j]
				&& !((j==2 || j==5) && wm.wmmat[j]==65536)) return false;
		}
		if (inter) {
			for (unsigned i=0;i<8;++i) {
				a[31+i]=a[1];
				a[39+i]=0x40004000;
				if (!i || !s.enable_order_hint) continue;
				const unsigned hint=ref[i-1].hint,range=2u<<p.order_hint_bits_minus_1;
				if (hint>=range) return false;
				const unsigned distance=(hint+range-p.order_hint)&(range-1);
				if (distance && distance<range/2) a[6]|=1u<<(8+i);
				if (distance<range/2) a[7]|=1u<<(24+i);
				a[47+i/4]|=hint<<(8*(i%4));
			}
		}
		pictureWords=51;
		segmentCount=count;
		return true;
	}
};
}
