// SPDX-License-Identifier: MIT
// Build independently against the pinned Intel Gen12 constructors. Supply
// field values from the original libva input, never from our parsed Frame.
#include "mhw_vdbox_mfx_hwcmd_g12_X.h"
static void checkIntel(const renku_vld_part* parts,unsigned count,const n150_media::AvcMfx& output,bool inter=false)
{
	using HW=mhw_vdbox_mfx_g12_X;
	const auto& p=*reinterpret_cast<const Picture*>(parts[0].address);
	const auto& first=*reinterpret_cast<const Slice*>(parts[2].address);
	const unsigned w=p.picture_width_in_mbs_minus1+1,h=p.picture_height_in_mbs_minus1+1;
	HW::MFX_AVC_IMG_STATE_CMD image;
	image.DW1.FrameSize=w*h;
	image.DW2.FrameHeight=h-1;
	image.DW2.FrameWidth=w-1;
	image.DW3.SecondChromaQpOffset=p.second_chroma_qp_index_offset;
	image.DW3.FirstChromaQpOffset=p.chroma_qp_index_offset;
	image.DW3.WeightedPredFlag=p.pic_fields.bits.weighted_pred_flag;
	image.DW3.WeightedBipredIdc=p.pic_fields.bits.weighted_bipred_idc;
	image.DW4.Chromaformatidc=p.seq_fields.bits.chroma_format_idc;
	image.DW4.Entropycodingflag=p.pic_fields.bits.entropy_coding_mode_flag;
	image.DW4.Imgdisposableflag=!p.pic_fields.bits.reference_pic_flag;
	image.DW4.Constrainedipredflag=p.pic_fields.bits.constrained_intra_pred_flag;
	image.DW4.Direct8X8Infflag=p.seq_fields.bits.direct_8x8_inference_flag;
	image.DW4.Transform8X8Flag=p.pic_fields.bits.transform_8x8_mode_flag;
	image.DW4.Framembonlyflag=p.seq_fields.bits.frame_mbs_only_flag;
	image.DW5.TrellisQuantizationChromaDisableTqchromadisable=1;
	image.DW13.NumberOfActiveReferencePicturesFromL0=first.num_ref_idx_l0_active_minus1+1;
	image.DW13.NumberOfActiveReferencePicturesFromL1=first.num_ref_idx_l1_active_minus1+1;
	image.DW13.NumberOfReferenceFrames=inter;
	image.DW13.InitialQpValue=p.pic_init_qp_minus26;
	image.DW14.Log2MaxFrameNumMinus4=p.seq_fields.bits.log2_max_frame_num_minus4;
	image.DW14.Log2MaxPicOrderCntLsbMinus4=p.seq_fields.bits.log2_max_pic_order_cnt_lsb_minus4;
	image.DW14.DeblockingFilterControlPresentFlag=p.pic_fields.bits.deblocking_filter_control_present_flag;
	image.DW14.PicOrderCntType=p.seq_fields.bits.pic_order_cnt_type;
	static_assert(sizeof(image)==sizeof(output.image));
	for (unsigned i=0;i<HW::MFX_AVC_IMG_STATE_CMD::dwSize;++i) {
		uint32_t expected=0;
		memcpy(&expected,reinterpret_cast<const uint8_t*>(&image)+i*4,4);
		if (expected!=output.image[i])
			fprintf(stderr,"AVC_IMG DW%u expected=%08x actual=%08x\n",i,expected,output.image[i]);
		assert(expected==output.image[i]);
	}
	const auto* iq=reinterpret_cast<const uint8_t*>(parts[1].address);
	for (unsigned i=0,offset=0;i<4;i++) {
		HW::MFX_QM_STATE_CMD matrix;
		static_assert(sizeof(matrix)==sizeof(output.qm[0]));
		matrix.DW1.Obj0.Avc=i;
		const unsigned size=i<2 ? 48 : 64;
		memcpy(matrix.ForwardQuantizerMatrix,iq+offset,size);
		assert(!memcmp(&matrix,output.qm[i],sizeof(matrix)));
		offset+=size;
	}
	for (unsigned i=0,offset=0;i<count;++i) {
		const auto& s=*reinterpret_cast<const Slice*>(parts[2+2*i].address);
		const bool last=i+1==count;
		const unsigned next=last ? w*h :
			reinterpret_cast<const Slice*>(parts[4+2*i].address)->first_mb_in_slice;
		HW::MFX_AVC_SLICE_STATE_CMD slice;
		slice.DW1.SliceType=s.slice_type;
		if (inter) {
			slice.DW2.NumberOfReferencePicturesInInterPredictionList0=1;
			slice.DW3.WeightedPredictionIndicator=p.pic_fields.bits.weighted_pred_flag;
		}
		slice.DW2.Log2WeightDenomLuma=s.luma_log2_weight_denom;
		slice.DW2.Log2WeightDenomChroma=s.chroma_log2_weight_denom;
		slice.DW3.DisableDeblockingFilterIndicator=s.disable_deblocking_filter_idc;
		slice.DW3.CabacInitIdc10=s.cabac_init_idc;
		slice.DW3.SliceQuantizationParameter=26+p.pic_init_qp_minus26+s.slice_qp_delta;
		slice.DW3.SliceAlphaC0OffsetDiv2=s.slice_alpha_c0_offset_div2;
		slice.DW3.SliceBetaOffsetDiv2=s.slice_beta_offset_div2;
		slice.DW4.SliceStartMbNum=s.first_mb_in_slice;
		slice.DW4.SliceVerticalPosition=s.first_mb_in_slice/w;
		slice.DW4.SliceHorizontalPosition=s.first_mb_in_slice%w;
		slice.DW5.NextSliceVerticalPosition=next/w;
		slice.DW5.NextSliceHorizontalPosition=next%w;
		slice.DW6.IsLastSlice=last;
		slice.DW9.Roundintra=5;
		slice.DW9.Roundintraenable=1;
		slice.DW9.Roundinter=2;
		static_assert(sizeof(slice)==sizeof(output.pairs[0].slice));
		assert(!memcmp(&slice,output.pairs[i].slice,sizeof(slice)));
		HW::MFD_AVC_BSD_OBJECT_CMD bsd;
		const unsigned bits=(p.pic_fields.bits.entropy_coding_mode_flag ?
			((s.slice_data_bit_offset+7u)/8)*8 : s.slice_data_bit_offset)-8;
		bsd.DW1.IndirectBsdDataLength=s.slice_data_size;
		bsd.DW2.IndirectBsdDataStartAddress=offset;
		bsd.DW3.IntraPredmode4X48X8LumaErrorControlBit=1;
		bsd.DW4.FirstMacroblockMbBitOffset=bits;
		bsd.DW4.FirstMbByteOffsetOfSliceDataOrSliceHeader=bits/8+1;
		bsd.DW4.LastsliceFlag=last;
		bsd.DW4.FixPrevMbSkipped=1;
		bsd.DW5.IntraPredictionErrorControlBitAppliedToIntra16X16Intra8X8Intra4X4LumaAndChroma=1;
		bsd.DW5.Intra8X84X4PredictionErrorConcealmentControlBit=1;
		bsd.DW5.ISliceConcealmentMode=1;
		static_assert(sizeof(bsd)==sizeof(output.pairs[0].bsd));
		assert(!memcmp(&bsd,output.pairs[i].bsd,sizeof(bsd)));
		offset+=s.slice_data_size;
	}
	if (!inter) printf("PASS intel-media-24.4.4 Gen12 constructor comparison packets=%u words=%u\n",
		5+2*count,93+18*count);
}
