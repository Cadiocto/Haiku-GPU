// SPDX-License-Identifier: MIT
// Corresponds to Intel media-driver 24.4.4, Gen12 VP9 segment decode
// and AVP_INLOOP_FILTER_STATE. All sources are copied VA 1.22 objects.
#pragma once
#include <va/va.h>
#include <string.h>

namespace n150_tiles {
struct Gen12Filters {
	uint32_t words[64];
	unsigned used=0;

	bool hcp(const VADecPictureParameterBufferVP9& p,const VASliceParameterBufferVP9& s,bool ten)
	{
		used=0;
		const unsigned segments=p.pic_fields.bits.segmentation_enabled ? 8:1;
		const int dc=ten ? 5347:1336,ac=ten ? 7312:1828; // VP9 qlookup[255]
		for (const auto v:s.va_reserved) if (v) return false;
		for (unsigned i=0;i<segments;++i) {
			const auto& a=s.seg_param[i];
			const auto& b=a.segment_flags.fields;
			if ((a.segment_flags.value&~15) || a.luma_dc_quant_scale<4 || a.luma_dc_quant_scale>dc
				|| a.chroma_dc_quant_scale<4 || a.chroma_dc_quant_scale>dc
				|| a.luma_ac_quant_scale<4 || a.luma_ac_quant_scale>ac
				|| a.chroma_ac_quant_scale<4 || a.chroma_ac_quant_scale>ac) return false;
			for (const auto v:a.va_reserved) if (v) return false;
			uint32_t* cmd=words+i*8;
			cmd[0]=0x73b20006;
			cmd[1]=i;
			// Stale feature flags may survive a frame disabling segmentation.
			cmd[2]=segments==1 ? 0:b.segment_reference_skipped
				|(b.segment_reference<<1)|(b.segment_reference_enabled<<3);
			cmd[3]=cmd[4]=0;
			for (unsigned j=0;j<8;++j) {
				const auto level=a.filter_level[j/2][j%2];
				if (level>63) return false;
				cmd[3+j/4]|=uint32_t(level)<<(8*(j%4));
			}
			cmd[5]=a.luma_dc_quant_scale|(uint32_t(a.luma_ac_quant_scale)<<16);
			cmd[6]=a.chroma_dc_quant_scale|(uint32_t(a.chroma_ac_quant_scale)<<16);
			cmd[7]=0;
		}
		used=segments*8;
		return true;
	}

	// Single pipe, no horizontal super-resolution. Without super-resolution
	// this state is identical across tile columns and can be replayed.
	bool avp(const VADecPictureParameterBufferAV1& p)
	{
		used=0;
		const auto& m=p.mode_control_fields.bits;
		const auto& f=p.loop_filter_info_fields.bits;
		const auto& lr=p.loop_restoration_fields.bits;
		const auto& pic=p.pic_info_fields.bits;
		if (pic.use_superres || p.superres_scale_denominator!=8 || pic.large_scale_tile
			|| (pic.disable_cdf_update && !pic.disable_frame_end_update_cdf)
			|| m.reserved || f.reserved || lr.reserved || lr.lr_unit_shift>2
			|| m.tx_mode>2 || (m.delta_lf_present_flag && (!m.delta_q_present_flag || pic.allow_intrabc))
			|| (!m.delta_lf_present_flag && (m.log2_delta_lf_res || m.delta_lf_multi))
			|| p.filter_level[0]>63 || p.filter_level[1]>63
			|| p.filter_level_u>63 || p.filter_level_v>63
			|| p.cdef_bits>3 || p.cdef_damping_minus_3>3) return false;
		memset(words,0,15*sizeof(uint32_t));
		words[0]=0x71b3000d;
		words[1]=p.filter_level[0]|(p.filter_level[1]<<6)|(p.filter_level_u<<12)
			|(p.filter_level_v<<18)|(f.sharpness_level<<24)|(f.mode_ref_delta_enabled<<27)
			|(m.log2_delta_lf_res<<28)|(m.delta_lf_multi<<30)|(uint32_t(m.delta_lf_present_flag)<<31);
		for (unsigned i=0;i<10;++i) {
			const int delta=i<8 ? p.ref_deltas[i]:p.mode_deltas[i-8];
			if (delta< -64 || delta>63) return false;
			words[2+i/4]|=(uint32_t(delta)&127)<<(8*(i%4));
		}
		words[5]=(uint32_t(p.cdef_bits)<<28)|(uint32_t(p.cdef_damping_minus_3)<<30);
		for (unsigned i=0;i<8;++i) {
			const unsigned y=p.cdef_y_strengths[i],uv=p.cdef_uv_strengths[i];
			if (y>63 || uv>63 || (i>=(1u<<p.cdef_bits) && (y || uv))
				|| (!p.seq_info_fields.fields.enable_cdef && (y || uv || p.cdef_bits))) return false;
			words[5+i/4]|=y<<(6*(i%4));
			words[7+i/4]|=uv<<(6*(i%4));
		}
		words[9]=p.frame_width_minus1|(8u<<16);
		words[10]=lr.yframe_restoration_type|(lr.cbframe_restoration_type<<2)
			|(lr.crframe_restoration_type<<4);
		if (words[10]) words[10]|=(lr.lr_unit_shift+1u)<<8;
		if ((lr.cbframe_restoration_type || lr.crframe_restoration_type) && !lr.lr_uv_shift)
			words[10]|=1u<<10;
		used=15;
		return true;
	}
};
}
