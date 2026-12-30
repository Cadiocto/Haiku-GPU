// SPDX-License-Identifier: MIT
// Build separate expectations using Intel's actual Gen12 constructors,
// enum values and named fields, reading public VA types instead of wire bytes.
#include "mhw_vdbox_hcp_hwcmd_g12_X.h"
using G12=mhw_vdbox_hcp_g12_X;
static unsigned commands,dwords,slot[2],negativeQp;
static_assert(sizeof(Picture)==604 && sizeof(Slice)==264 && sizeof(VAPictureHEVC)==28);
static_assert(offsetof(Picture,pic_width_in_luma_samples)==448
	&& offsetof(Picture,st_rps_bits)==568 && offsetof(Slice,RefPicList)==20
	&& offsetof(Slice,five_minus_max_num_merge_cand)==246);

template<size_t N,typename Cmd>
static void check(const uint32_t (&words)[N],const Cmd& cmd)
{
	static_assert(sizeof(cmd)==sizeof(words));
	assert(!memcmp(words,&cmd,sizeof(cmd)));
	++commands;
	dwords+=N;
}

static void intel(const Queue::Frame& f,const Picture& p,const Slice& s)
{
	const auto& pf=p.pic_fields.bits;
	const auto& sf=s.LongSliceFlags.fields;
	const bool intra=p.slice_parsing_fields.bits.IdrPicFlag;
	G12::HCP_PIPE_MODE_SELECT_CMD mode;
	mode.DW1.CodecSelect=mode.CODEC_SELECT_DECODE;
	mode.DW1.CodecStandardSelect=mode.CODEC_STANDARD_SELECT_HEVC;
	mode.DW1.PipeWorkingMode=mode.PIPE_WORKING_MODE_LEGACYDECODERENCODERMODE_SINGLEPIPE;
	mode.DW1.MultiEngineMode=mode.MULTI_ENGINE_MODE_SINGLEENGINEMODEORCABACFEONLYDECODEMODE;
	mode.DW2.MediaSoftResetCounterPer1000Clocks=mode.MEDIA_SOFT_RESET_COUNTER_PER_1000_CLOCKS_DISABLE;
	check(f.pipe,mode);

	G12::HCP_SURFACE_STATE_CMD surface;
	const unsigned pitch=128*((p.pic_width_in_luma_samples*(bits==8 ? 1 : 2)+127)/128);
	const unsigned rows=64*((p.pic_height_in_luma_samples+63)/64);
	assert(f.storage.pitch==pitch && f.storage.uvRows==rows);
	assert(f.storage.surfaceBytes==pitch*(rows+rows/2));
	IntelSizes::checkStorage(f.storage,p.pic_width_in_luma_samples,p.pic_height_in_luma_samples,
		bits,p.log2_min_luma_coding_block_size_minus3+p.log2_diff_max_min_luma_coding_block_size+3);
	surface.DW1.SurfaceId=surface.SURFACE_ID_HEVCFORCURRENTDECODEDPICTURE;
	surface.DW1.SurfacePitchMinus1=pitch-1;
	surface.DW2.YOffsetForUCbInPixel=rows;
	surface.DW2.SurfaceFormat=bits==8 ? surface.SURFACE_FORMAT_PLANAR4208
		: surface.SURFACE_FORMAT_P010;
	surface.DW3.DefaultAlphaValue=0xffff;
	check(f.surface,surface);
	surface.DW1.SurfaceId=surface.SURFACE_ID_HEVCREFERENCEPICTURES;
	check(f.refSurface,surface);

	for (unsigned i=0;i<20;++i) {
		G12::HCP_QM_STATE_CMD matrix;
		const unsigned size=i/6;
		matrix.DW1.Sizeid=size;
		matrix.DW1.PredictionType=size==3 ? i-18 : i/3%2;
		matrix.DW1.ColorComponent=size==3 ? 0 : i%3;
		matrix.DW1.DcCoefficient=size>=2 ? 16 : 0;
		for (unsigned d=0;d<(size ? 16u : 4u);++d)
			matrix.Quantizermatrix[d]=0x10101010;
		check(f.qm[i],matrix);
	}

	G12::HCP_PIC_STATE_CMD pic;
	const unsigned cb=p.log2_min_luma_coding_block_size_minus3;
	pic.DW1.Framewidthinmincbminus1=(p.pic_width_in_luma_samples>>(cb+3))-1;
	pic.DW1.Frameheightinmincbminus1=(p.pic_height_in_luma_samples>>(cb+3))-1;
	pic.DW2.Mincusize=cb;
	pic.DW2.CtbsizeLcusize=cb+p.log2_diff_max_min_luma_coding_block_size;
	pic.DW2.Mintusize=p.log2_min_transform_block_size_minus2;
	pic.DW2.Maxtusize=p.log2_min_transform_block_size_minus2+p.log2_diff_max_min_transform_block_size;
	pic.DW2.Minpcmsize=p.log2_min_pcm_luma_coding_block_size_minus3;
	pic.DW2.Maxpcmsize=p.log2_min_pcm_luma_coding_block_size_minus3+p.log2_diff_max_min_pcm_luma_coding_block_size;
	pic.DW2.ChromaSubsampling=pf.chroma_format_idc;
	pic.DW3.Log2Maxtransformskipsize=2;
	pic.DW4.SampleAdaptiveOffsetEnabledFlag=p.slice_parsing_fields.bits.sample_adaptive_offset_enabled_flag;
	pic.DW4.CuQpDeltaEnabledFlag=pf.cu_qp_delta_enabled_flag;
	pic.DW4.DiffCuQpDeltaDepthOrNamedAsMaxDqpDepth=p.diff_cu_qp_delta_depth;
	pic.DW4.ConstrainedIntraPredFlag=pf.constrained_intra_pred_flag;
	pic.DW4.Log2ParallelMergeLevelMinus2=p.log2_parallel_merge_level_minus2;
	pic.DW4.SignDataHidingFlag=pf.sign_data_hiding_enabled_flag;
	pic.DW4.LoopFilterAcrossTilesEnabledFlag=pf.loop_filter_across_tiles_enabled_flag;
	pic.DW4.Bottomfield=1;
	pic.DW4.TransformSkipEnabledFlag=pf.transform_skip_enabled_flag;
	pic.DW4.AmpEnabledFlag=pf.amp_enabled_flag;
	pic.DW4.StrongIntraSmoothingEnableFlag=pf.strong_intra_smoothing_enabled_flag;
	pic.DW5.PicCbQpOffset=p.pps_cb_qp_offset;
	pic.DW5.PicCrQpOffset=p.pps_cr_qp_offset;
	pic.DW5.MaxTransformHierarchyDepthIntraOrNamedAsTuMaxDepthIntra=p.max_transform_hierarchy_depth_intra;
	pic.DW5.MaxTransformHierarchyDepthInterOrNamedAsTuMaxDepthInter=p.max_transform_hierarchy_depth_inter;
	pic.DW5.PcmSampleBitDepthChromaMinus1=p.pcm_sample_bit_depth_chroma_minus1;
	pic.DW5.PcmSampleBitDepthLumaMinus1=p.pcm_sample_bit_depth_luma_minus1;
	pic.DW5.BitDepthChromaMinus8=p.bit_depth_chroma_minus8;
	pic.DW5.BitDepthLumaMinus8=p.bit_depth_luma_minus8;
	check(f.picture,pic);

	unsigned l0=0;
	if (!intra) {
		const auto& ref=p.ReferenceFrames[s.RefPicList[0][0]];
		assert(f.refCount>0 && f.refCount<=2);
		for (unsigned i=0;i<s.RefPicList[0][0];++i)
			l0+=!(p.ReferenceFrames[i].flags&VA_PICTURE_HEVC_INVALID);
		assert(l0<f.refCount && f.l0==l0 && f.references[l0].target==ref.picture_id
			&& f.references[l0].sequence+1==f.ticket.output.sequence);
		++slot[l0];
		G12::HCP_REF_IDX_STATE_CMD index;
		index.DW1.NumRefIdxLRefpiclistnumActiveMinus1=s.num_ref_idx_l0_active_minus1;
		auto& entry=index.Entries[0].DW0;
		entry.ReferencePictureTbValue=p.CurrPic.pic_order_cnt-ref.pic_order_cnt;
		entry.ListEntryLxReferencePictureFrameIdRefaddr07=l0;
		entry.BottomFieldFlag=1;
		check(f.ref,index);
	} else {
		assert(!f.refCount);
		// Independent, unmodified Gen12 constructor. A dummy IDR entry
		// is an empty command, not the omission of REF_IDX_STATE.
		G12::HCP_REF_IDX_STATE_CMD dummy;
		check(f.ref,dummy);
	}

	G12::HCP_SLICE_STATE_CMD slice;
	const int qp=26+p.init_qp_minus26+s.slice_qp_delta;
	negativeQp+=qp<0;
	slice.DW3.SliceType=sf.slice_type;
	slice.DW3.Lastsliceofpic=sf.LastSliceOfPic;
	slice.DW3.SliceqpSignFlag=qp<0;
	slice.DW3.Sliceqp=abs(qp);
	slice.DW3.SliceTemporalMvpEnableFlag=sf.slice_temporal_mvp_enabled_flag;
	slice.DW4.SliceLoopFilterAcrossSlicesEnabledFlag=sf.slice_loop_filter_across_slices_enabled_flag;
	slice.DW4.SliceSaoLumaFlag=sf.slice_sao_luma_flag;
	slice.DW4.SliceSaoChromaFlag=sf.slice_sao_chroma_flag;
	slice.DW4.Islowdelay=!intra;
	slice.DW4.CollocatedFromL0Flag=sf.collocated_from_l0_flag;
	slice.DW4.Maxmergeidx=5-s.five_minus_max_num_merge_cand-1;
	slice.DW4.Collocatedrefidx=sf.slice_temporal_mvp_enabled_flag ? l0 : 0;
	slice.DW5.Sliceheaderlength=s.slice_data_byte_offset;
	slice.DW6.Value=0; // Gen12 decode overrides constructor rounding
	check(f.slice,slice);
	G12::HCP_BSD_OBJECT_CMD bsd;
	bsd.DW1.IndirectBsdDataLength=s.slice_data_size;
	bsd.DW2.IndirectDataStartAddress=s.slice_data_offset;
	check(f.bsd,bsd);
}
