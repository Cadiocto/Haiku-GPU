// SPDX-License-Identifier: MIT
// Compare each field against the typed constructor from Intel 24.4.4.
namespace filters {
static unsigned words,refused,synthetic;
static void check(const Gen12Filters& f,const Picture& p,bool extra)
{
	assert(f.used==15);
#ifdef RUN002_INTEL_TILE_COMPARE
	mhw_vdbox_avp_g12_X::AVP_INLOOP_FILTER_STATE_CMD c;
	const auto& m=p.mode_control_fields.bits;
	const auto& l=p.loop_filter_info_fields.bits;
	c.DW1.LumaYDeblockerFilterLevelVertical=p.filter_level[0];
	c.DW1.LumaYDeblockerFilterLevelHorizontal=p.filter_level[1];
	c.DW1.ChromaUDeblockerFilterLevel=p.filter_level_u;
	c.DW1.ChromaVDeblockerFilterLevel=p.filter_level_v;
	c.DW1.DeblockerFilterSharpnessLevel=l.sharpness_level;
	c.DW1.DeblockerFilterModeRefDeltaEnableFlag=l.mode_ref_delta_enabled;
	c.DW1.DeblockerDeltaLfResolution=m.log2_delta_lf_res;
	c.DW1.DeblockerFilterDeltaLfMultiFlag=m.delta_lf_multi;
	c.DW1.DeblockerFilterDeltaLfPresentFlag=m.delta_lf_present_flag;
	c.DW2.DeblockerFilterRefDeltas0=p.ref_deltas[0];
	c.DW2.DeblockerFilterRefDeltas1=p.ref_deltas[1];
	c.DW2.DeblockerFilterRefDeltas2=p.ref_deltas[2];
	c.DW2.DeblockerFilterRefDeltas3=p.ref_deltas[3];
	c.DW3.DeblockerFilterRefDeltas4=p.ref_deltas[4];
	c.DW3.DeblockerFilterRefDeltas5=p.ref_deltas[5];
	c.DW3.DeblockerFilterRefDeltas6=p.ref_deltas[6];
	c.DW3.DeblockerFilterRefDeltas7=p.ref_deltas[7];
	c.DW4.DeblockerFilterModeDeltas0=p.mode_deltas[0];
	c.DW4.DeblockerFilterModeDeltas1=p.mode_deltas[1];
	c.DW5.CdefYStrength0=p.cdef_y_strengths[0];
	c.DW5.CdefYStrength1=p.cdef_y_strengths[1];
	c.DW5.CdefYStrength2=p.cdef_y_strengths[2];
	c.DW5.CdefYStrength3=p.cdef_y_strengths[3];
	c.DW5.CdefBits=p.cdef_bits;
	c.DW5.CdefFilterDampingFactorMinus3=p.cdef_damping_minus_3;
	c.DW6.CdefYStrength4=p.cdef_y_strengths[4];
	c.DW6.CdefYStrength5=p.cdef_y_strengths[5];
	c.DW6.CdefYStrength6=p.cdef_y_strengths[6];
	c.DW6.CdefYStrength7=p.cdef_y_strengths[7];
	c.DW7.CdefUvStrength0=p.cdef_uv_strengths[0];
	c.DW7.CdefUvStrength1=p.cdef_uv_strengths[1];
	c.DW7.CdefUvStrength2=p.cdef_uv_strengths[2];
	c.DW7.CdefUvStrength3=p.cdef_uv_strengths[3];
	c.DW8.CdefUvStrength4=p.cdef_uv_strengths[4];
	c.DW8.CdefUvStrength5=p.cdef_uv_strengths[5];
	c.DW8.CdefUvStrength6=p.cdef_uv_strengths[6];
	c.DW8.CdefUvStrength7=p.cdef_uv_strengths[7];
	c.DW9.SuperResUpscaledFrameWidthMinus1=w-1;
	c.DW9.SuperResDenom=8;
	const auto& lr=p.loop_restoration_fields.bits;
	c.DW10.FrameLoopRestorationFilterTypeForLumaY=lr.yframe_restoration_type;
	c.DW10.FrameLoopRestorationFilterTypeForChromaU=lr.cbframe_restoration_type;
	c.DW10.FrameLoopRestorationFilterTypeForChromaV=lr.crframe_restoration_type;
	if (lr.cbframe_restoration_type || lr.crframe_restoration_type)
		c.DW10.UseSameLoopRestorationUnitSizeForChromasUvFlag=!lr.lr_uv_shift;
	if (lr.cbframe_restoration_type || lr.crframe_restoration_type || lr.yframe_restoration_type)
		c.DW10.LoopRestorationUnitSizeForLumaY=lr.lr_unit_shift+1;
	assert(f.used*4==sizeof(c) && !memcmp(f.words,&c,sizeof(c)));
	(extra ? synthetic:words)+=f.used;
#else
	(void)p;
	(void)extra;
#endif
}
static void check(const Gen12Filters& f,const VASliceParameterBufferVP9& s,unsigned count,bool extra)
{
	assert(f.used==count*8);
#ifdef RUN002_INTEL_TILE_COMPARE
	for (unsigned i=0;i<count;++i) {
		mhw_vdbox_hcp_g12_X::HCP_VP9_SEGMENT_STATE_CMD c;
		const auto& a=s.seg_param[i];
		const auto& b=a.segment_flags.fields;
		c.DW1.SegmentId=i;
		if (count==8) {
			c.DW2.SegmentSkipped=b.segment_reference_skipped;
			c.DW2.SegmentReference=b.segment_reference;
			c.DW2.SegmentReferenceEnabled=b.segment_reference_enabled;
		}
		c.DW3.Filterlevelref0Mode0=a.filter_level[0][0];
		c.DW3.Filterlevelref0Mode1=a.filter_level[0][1];
		c.DW3.Filterlevelref1Mode0=a.filter_level[1][0];
		c.DW3.Filterlevelref1Mode1=a.filter_level[1][1];
		c.DW4.Filterlevelref2Mode0=a.filter_level[2][0];
		c.DW4.Filterlevelref2Mode1=a.filter_level[2][1];
		c.DW4.Filterlevelref3Mode0=a.filter_level[3][0];
		c.DW4.Filterlevelref3Mode1=a.filter_level[3][1];
		c.DW5.LumaDcQuantScaleDecodeModeOnly=a.luma_dc_quant_scale;
		c.DW5.LumaAcQuantScaleDecodeModeOnly=a.luma_ac_quant_scale;
		c.DW6.ChromaDcQuantScaleDecodeModeOnly=a.chroma_dc_quant_scale;
		c.DW6.ChromaAcQuantScaleDecodeModeOnly=a.chroma_ac_quant_scale;
		static_assert(sizeof(c)==8*4);
		assert(!memcmp(f.words+i*8,&c,sizeof(c)));
	}
	(extra ? synthetic:words)+=f.used;
#else
	(void)s;
	(void)extra;
#endif
}
static void avp(Gen12TileBatch& b,Picture p,const Tile* t,unsigned bytes)
{
	check(b.filter,p,false);
	auto reject=[&](auto& value,auto bad) {
		const auto old=value;
		value=bad;
		assert(!b.avp(p,ten,t,4,bytes) && !b.used && !b.filter.used);
		value=old;
		++refused;
	};
	reject(p.filter_level[0],64);
	reject(p.filter_level_v,64);
	reject(p.ref_deltas[7],-65);
	reject(p.mode_deltas[1],64);
	reject(p.cdef_bits,4);
	reject(p.cdef_damping_minus_3,4);
	reject(p.cdef_uv_strengths[0],64);
	reject(p.loop_restoration_fields.value,0xc0);
	reject(p.mode_control_fields.value,1u<<3);
	reject(p.superres_scale_denominator,16);
	p.seq_info_fields.fields.enable_cdef=1;
	p.cdef_bits=3;
	p.cdef_damping_minus_3=3;
	for (unsigned i=0;i<8;++i) {
		p.cdef_y_strengths[i]=i*9;
		p.cdef_uv_strengths[i]=63-i*8;
	}
	p.mode_control_fields.bits.delta_q_present_flag=1;
	p.mode_control_fields.bits.delta_lf_present_flag=1;
	p.mode_control_fields.bits.delta_lf_multi=1;
	p.mode_control_fields.bits.log2_delta_lf_res=3;
	p.ref_deltas[7]=-64;
	p.mode_deltas[1]=63;
	p.loop_restoration_fields.bits.lr_unit_shift=2;
	p.loop_restoration_fields.bits.cbframe_restoration_type=2;
	p.loop_restoration_fields.bits.lr_uv_shift=0;
	assert(b.avp(p,ten,t,4,bytes));
	check(b.filter,p,true);
}
static void hcp(Gen12TileBatch& b,VADecPictureParameterBufferVP9 p,
	VASliceParameterBufferVP9 s,const uint8_t* frame,unsigned size)
{
	check(b.filter,s,p.pic_fields.bits.segmentation_enabled ? 8:1,false);
	auto reject=[&](auto& value,auto bad) {
		const auto old=value;
		value=bad;
		assert(!b.hcp(p,ten,size,s,frame) && !b.used && !b.filter.used);
		value=old;
		++refused;
	};
	reject(s.seg_param[0].filter_level[3][1],64);
	reject(s.seg_param[0].luma_dc_quant_scale,-1);
	reject(s.seg_param[0].chroma_ac_quant_scale,ten ? 7313:1829);
	reject(s.seg_param[0].segment_flags.value,16);
	reject(s.slice_data_offset,1);
	reject(s.slice_data_flag,VA_SLICE_DATA_FLAG_BEGIN);
	reject(s.slice_data_size,size-1);
	// Independently walk the three network-order tile length prefixes.
	std::vector<uint8_t> copy(frame,frame+size);
	unsigned off=p.frame_header_length_in_bytes+p.first_partition_size;
	for (unsigned i=0;i<3;++i) {
		assert(size-off>=4);
		uint32_t n=0;
		for (unsigned j=0;j<4;++j) n=n*256+frame[off+j];
		assert(n && n<size-off-4);
		for (uint8_t fill:{0,255}) {
			memset(copy.data()+off,fill,4);
			assert(!b.hcp(p,ten,size,s,copy.data()) && !b.used && !b.filter.used);
			++refused;
		}
		memcpy(copy.data()+off,frame+off,4);
		assert(!vp9Tiles(p,ten,frame,off+3) && !vp9Tiles(p,ten,frame,off+4+n));
		refused+=2;
		off+=4+n;
	}
	p.pic_fields.bits.segmentation_enabled=1;
	for (unsigned i=0;i<8;++i) {
		auto& a=s.seg_param[i];
		a=s.seg_param[0];
		a.segment_flags.value=(2*(i%4)+1)|(i>=4 ? 8:0);
		a.filter_level[i%4][i%2]=63-i;
	}
	assert(b.hcp(p,ten,size,s,frame));
	check(b.filter,s,8,true);
	reject(s.seg_param[7].chroma_dc_quant_scale,ten ? 5348:1337);
}
}
