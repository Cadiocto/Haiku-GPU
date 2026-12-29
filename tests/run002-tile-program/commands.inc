// SPDX-License-Identifier: MIT
// Typed Gen12 Intel 24.4.4 constructors, separate from the packed writer.
namespace oracle {
using A=mhw_vdbox_avp_g12_X;
using V=mhw_vdbox_hcp_g12_X;
static unsigned words;
static void check(const uint32_t* actual,const void* typed,unsigned n)
{
	if (memcmp(actual,typed,n*4)) {
		for (unsigned i=0;i<n;++i) {
			uint32_t expected;
			memcpy(&expected,static_cast<const unsigned char*>(typed)+4*i,4);
			if (actual[i]!=expected)
				fprintf(stderr,"command %08x DW%u %08x != %08x\n",actual[0],i,actual[i],expected);
		}
		abort();
	}
	words+=n;
}
static unsigned tilePitch() { return ((w*(ten ? 2:1)+127)/128)*128; }
static unsigned chromaStart() { return ((h+63)/64)*64; }
template<class Surface>
static void surface(const Gen12TilePackets& p)
{
	for (unsigned i=0;i<p.surfaces;++i) {
		Surface s;
		s.DW1.SurfaceId=i ? (av1 ? 6:2)+i-1:0;
		s.DW1.SurfacePitchMinus1=tilePitch()-1;
		s.DW2.SurfaceFormat=ten ? s.SURFACE_FORMAT_P010:s.SURFACE_FORMAT_PLANAR4208;
		s.DW2.YOffsetForUCbInPixel=chromaStart();
		s.DW3.DefaultAlphaValue=av1 ? 0:65535;
		check(p.surface[i],&s,s.dwSize);
	}
}
static void common(const Gen12TilePackets& p)
{
	assert(p.pitch==tilePitch() && p.uvRows==chromaStart()
		&& p.surfaceBytes==tilePitch()*chromaStart()*3/2);
	assert(p.mode[0]==0x68000100 && p.mode[p.modeWords-1]==0x68000100);
	const unsigned startPage=0x401,endPage=startPage+(p.packed+4095)/4096;
	assert(p.mapped==(endPage-startPage+1)*4096);
	if (av1) {
		A::AVP_PIPE_MODE_SELECT_CMD mode;
		mode.DW1.CodecStandardSelect=mode.CODEC_STANDARD_SELECT_AV1;
		assert(p.modeWords==mode.dwSize+2);
		check(p.mode+1,&mode,mode.dwSize);
		surface<A::AVP_SURFACE_STATE_CMD>(p);
		A::AVP_IND_OBJ_BASE_ADDR_STATE_CMD ind;
		ind.AvpIndirectBitstreamObjectBaseAddress.DW0_1.BaseAddress=startPage;
		ind.AvpIndirectBitstreamObjectAccessUpperBound.DW0_1.BaseAddress=endPage;
		ind.AvpIndirectBitstreamObjectMemoryAddressAttributes.DW0.BaseAddressIndexToMemoryObjectControlStateMocsTables=3;
		assert(p.indirectWords==ind.dwSize);
		check(p.indirect,&ind,ind.dwSize);
	} else {
		V::HCP_PIPE_MODE_SELECT_CMD mode;
		mode.DW1.CodecStandardSelect=mode.CODEC_STANDARD_SELECT_VP9;
		assert(p.modeWords==mode.dwSize+2);
		check(p.mode+1,&mode,mode.dwSize);
		surface<V::HCP_SURFACE_STATE_CMD>(p);
		V::HCP_IND_OBJ_BASE_ADDR_STATE_CMD ind;
		ind.HcpIndirectBitstreamObjectBaseAddress.DW0_1.Graphicsaddress4712=startPage;
		ind.HcpIndirectBitstreamObjectAccessUpperBound.DW0_1.Graphicsaddress4712=endPage;
		ind.HcpIndirectBitstreamObjectMemoryAddressAttributes.DW0.BaseAddressIndexToMemoryObjectControlStateMocsTables=3;
		assert(p.indirectWords==ind.dwSize);
		check(p.indirect,&ind,ind.dwSize);
	}
}
static void vp9(const Gen12TilePackets& out,const VADecPictureParameterBufferVP9& p,
	unsigned start,unsigned first)
{
	const auto& f=p.pic_fields.bits;
	const bool inter=f.frame_type && !f.intra_only;
	V::HCP_VP9_PIC_STATE_CMD c;
	c.DW0.DwordLength=10;
	c.DW1.FrameWidthInPixelsMinus1=w-1;
	c.DW1.FrameHeightInPixelsMinus1=h-1;
	c.DW2.FrameType=f.frame_type;
	c.DW2.AdaptProbabilitiesFlag=!f.error_resilient_mode && !f.frame_parallel_decoding_mode;
	c.DW2.IntraonlyFlag=f.intra_only;
	c.DW2.RefreshFrameContext=f.refresh_frame_context;
	c.DW2.ErrorResilientMode=f.error_resilient_mode;
	c.DW2.FrameParallelDecodingMode=f.frame_parallel_decoding_mode;
	c.DW2.FilterLevel=p.filter_level;
	c.DW2.SharpnessLevel=p.sharpness_level;
	c.DW2.SegmentationEnabled=f.segmentation_enabled;
	c.DW2.SegmentationUpdateMap=f.segmentation_enabled && f.segmentation_update_map;
	c.DW2.LosslessMode=f.lossless_flag;
	c.DW2.SegmentIdStreamoutEnable=c.DW2.SegmentationUpdateMap;
	c.DW2.SegmentIdStreaminEnable=!inter || f.error_resilient_mode ||
		(f.segmentation_enabled && (!f.segmentation_update_map || f.segmentation_temporal_update));
	c.DW3.Log2TileColumn=c.DW3.Log2TileRow=1;
	c.DW3.ProfileLevel=c.DW3.Bitdepthminus8=ten ? 2:0;
	c.DW10.UncompressedHeaderLengthInBytes70=start;
	c.DW10.FirstPartitionSizeInBytes150=first;
	assert(out.surfaces==(inter ? 4u:1u));
	if (inter) {
		c.DW2.AllowHiPrecisionMv=f.allow_high_precision_mv;
		c.DW2.McompFilterType=f.mcomp_filter_type;
		c.DW2.RefFrameSignBias02=f.last_ref_frame_sign_bias+2*f.golden_ref_frame_sign_bias+4*f.alt_ref_frame_sign_bias;
		c.DW2.LastFrameType=submits>=2; // known display-order I P P P P P
		c.DW2.UsePrevInFindMvReferences=submits>=2 && !f.error_resilient_mode;
		c.DW2.SegmentationTemporalUpdate=f.segmentation_temporal_update && c.DW2.SegmentationUpdateMap;
		c.DW4.HorizontalScaleFactorForLast=c.DW4.VerticalScaleFactorForLast=1<<14;
		c.DW5.HorizontalScaleFactorForGolden=c.DW5.VerticalScaleFactorForGolden=1<<14;
		c.DW6.HorizontalScaleFactorForAltref=c.DW6.VerticalScaleFactorForAltref=1<<14;
		c.DW7.LastFrameWidthInPixelsMinus1=w-1;
		c.DW7.LastFrameHieghtInPixelsMinus1=h-1;
		c.DW8.GoldenFrameWidthInPixelsMinus1=w-1;
		c.DW8.GoldenFrameHieghtInPixelsMinus1=h-1;
		c.DW9.AltrefFrameWidthInPixelsMinus1=w-1;
		c.DW9.AltrefFrameHieghtInPixelsMinus1=h-1;
	}
	assert(out.state.pictureWords==12);
	check(out.state.picture,&c,12);
	V::HCP_BSD_OBJECT_CMD bsd;
	bsd.DW1.IndirectBsdDataLength=out.packed-start;
	bsd.DW2.IndirectDataStartAddress=start;
	check(out.tiles.words,&bsd,3);
}

static void segments(const Gen12TilePicture& out,const Picture& p)
{
	const unsigned n=p.seg_info.segment_info_fields.bits.enabled ? 8:1;
	assert(out.segmentCount==n);
	for (unsigned i=0;i<n;++i) {
		A::AVP_SEGMENT_STATE_CMD c;
		c.DW1.SegmentId=i;
		if (n==8) {
			const auto* d=p.seg_info.feature_data[i];
			c.DW2.SegmentFeatureMask=p.seg_info.feature_mask[i];
			c.DW2.SegmentDeltaQindex=d[0];
			c.DW3.SegmentDeltaLoopFilterLevelLumaVertical=d[1];
			c.DW3.SegmentDeltaLoopFilterLevelLumaHorizontal=d[2];
			c.DW3.SegmentDeltaLoopFilterLevelChromaU=d[3];
			c.DW3.SegmentDeltaLoopFilterLevelChromaV=d[4];
			c.DW3.SegmentReferenceFrame=d[5];
			c.DW2.SegmentBlockSkipFlag=d[6];
			c.DW2.SegmentBlockGlobalmvFlag=d[7];
		}
		const bool lossless=!p.y_dc_delta_q && !p.u_dc_delta_q && !p.u_ac_delta_q
			&& !p.v_dc_delta_q && !p.v_ac_delta_q
			&& (p.base_qindex+(n==8 ? p.seg_info.feature_data[i][0]:0)<=0);
		c.DW2.SegmentLosslessFlag=lossless;
		const auto& q=p.qmatrix_fields.bits;
		c.DW2.SegmentLumaYQmLevel=lossless || !q.using_qmatrix ? 15:q.qm_y;
		c.DW2.SegmentChromaUQmLevel=lossless || !q.using_qmatrix ? 15:q.qm_u;
		c.DW2.SegmentChromaVQmLevel=lossless || !q.using_qmatrix ? 15:q.qm_v;
		check(out.segments[i],&c,c.dwSize);
	}
}
static void avp(const Gen12TilePackets& out,const Picture& p)
{
	const auto& s=p.seq_info_fields.fields;
	const auto& f=p.pic_info_fields.bits;
	const auto& m=p.mode_control_fields.bits;
	const auto& lr=p.loop_restoration_fields.bits;
	assert(!p.seg_info.segment_info_fields.bits.enabled && p.base_qindex);
	A::AVP_PIC_STATE_CMD c;
	c.DW1.FrameWidthInPixelMinus1=w-1;
	c.DW1.FrameHeightInPixelMinus1=h-1;
	c.DW2.SequenceChromaSubsamplingFormat=1;
	c.DW2.SequencePixelBitDepthIdc=ten;
	c.DW2.SequenceSuperblockSizeUsed=s.use_128x128_superblock;
	c.DW2.SequenceEnableOrderHintFlag=s.enable_order_hint;
	c.DW2.SequenceOrderHintBitsMinus1=s.enable_order_hint ? p.order_hint_bits_minus_1:0;
	c.DW2.SequenceEnableFilterIntraFlag=s.enable_filter_intra;
	c.DW2.SequenceEnableIntraEdgeFilterFlag=s.enable_intra_edge_filter;
	c.DW2.SequenceEnableDualFilterFlag=s.enable_dual_filter;
	c.DW2.SequenceEnableInterIntraCompoundFlag=s.enable_interintra_compound;
	c.DW2.SequenceEnableMaskedCompoundFlag=s.enable_masked_compound;
	c.DW2.SequenceEnableJointCompoundFlag=s.enable_jnt_comp;
	c.DW3.AllowScreenContentToolsFlag=f.allow_screen_content_tools;
	c.DW3.ForceIntegerMvFlag=f.force_integer_mv;
	c.DW3.AllowWarpedMotionFlag=f.allow_warped_motion;
	c.DW3.UseCdefFilterFlag=s.enable_cdef;
	c.DW3.FrameLevelLoopRestorationFilterEnableFlag=lr.yframe_restoration_type ||
		lr.cbframe_restoration_type || lr.crframe_restoration_type;
	c.DW3.FrameType=f.frame_type;
	c.DW3.IntraonlyFlag=f.frame_type==0;
	c.DW3.ErrorResilientModeFlag=f.error_resilient_mode;
	c.DW3.PrimaryReferenceFrameIdx=p.primary_ref_frame;
	c.DW4.DeltaQPresentFlag=m.delta_q_present_flag;
	c.DW4.DeltaQRes=m.log2_delta_q_res;
	c.DW4.BaseQindex=p.base_qindex;
	c.DW4.YDcDeltaQ=p.y_dc_delta_q;
	c.DW5.UDcDeltaQ=p.u_dc_delta_q;
	c.DW5.UAcDeltaQ=p.u_ac_delta_q;
	c.DW5.VDcDeltaQ=p.v_dc_delta_q;
	c.DW5.VAcDeltaQ=p.v_ac_delta_q;
	c.DW6.AllowHighPrecisionMv=f.allow_high_precision_mv;
	c.DW6.McompFilterType=p.interp_filter;
	c.DW6.MotionModeSwitchableFlag=f.is_motion_mode_switchable;
	c.DW6.UseReferenceFrameMvSetFlag=f.use_ref_frame_mvs;
	c.DW6.CurrentFrameOrderHint=p.order_hint;
	c.DW7.ReducedTxSetUsed=m.reduced_tx_set_used;
	c.DW7.FrameTransformMode=m.tx_mode;
	for (unsigned i=0;i<7;++i) c.DW8.FrameLevelGlobalMotionInvalidFlags|=p.wm[i].invalid<<(i+1);
	c.DW30.ReferenceFrameIdx1=1; c.DW30.ReferenceFrameIdx2=2;
	c.DW30.ReferenceFrameIdx3=3; c.DW30.ReferenceFrameIdx4=4;
	c.DW30.ReferenceFrameIdx5=5; c.DW30.ReferenceFrameIdx6=6;
	c.DW30.ReferenceFrameIdx7=7;
	c.DW47.ReferenceFrameOrderHint0ForIntraFrame=p.order_hint;
	assert(out.surfaces==(submits ? 9u:1u));
	if (submits) {
		// In this bounded low-delay stream every reference precedes the
		// current frame. No wrap, skip modes or reference scaling.
		assert(p.order_hint==submits);
		unsigned hints[7]{};
		for (unsigned i=0;i<7;++i) {
			const unsigned id=p.ref_frame_map[p.ref_frame_idx[i]];
			auto& slot=TransportDriver::endpoint->surface(id);
			const auto& r=out.state.ref[i];
			assert(r.sequence==slot.tag && r.target==id && slot.tag);
			hints[i]=slot.tag-1;
			assert(hints[i]<submits);
		}
		c.DW47.ReferenceFrameOrderHint1ForLastFrame=hints[0];
		c.DW47.ReferenceFrameOrderHint2ForLast2Frame=hints[1];
		c.DW47.ReferenceFrameOrderHint3ForLast3Frame=hints[2];
		c.DW48.ReferenceFrameOrderHint4ForGoldenFrame=hints[3];
		c.DW48.ReferenceFrameOrderHint5ForBwdrefFrame=hints[4];
		c.DW48.ReferenceFrameOrderHint6ForAltref2Frame=hints[5];
		c.DW48.ReferenceFrameOrderHint7ForAltrefFrame=hints[6];
		c.DW31.Value=c.DW32.Value=c.DW33.Value=c.DW34.Value=c.DW35.Value=c.DW36.Value=
			c.DW37.Value=c.DW38.Value=(w-1)+(h-1)*65536;
		c.DW39.Value=c.DW40.Value=c.DW41.Value=c.DW42.Value=c.DW43.Value=c.DW44.Value=
			c.DW45.Value=c.DW46.Value=(1<<14)*(65536+1);
	}
	assert(out.state.pictureWords==c.dwSize);
	check(out.state.picture,&c,c.dwSize);
	segments(out.state,p);
}
}
