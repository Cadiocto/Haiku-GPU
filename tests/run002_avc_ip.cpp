// SPDX-License-Identifier: MIT
// Real libavcodec VA submissions, private driver, mock VCS registers and
// CPU NV12 fixture. No substitution of profiles in the ioctl adapter.
#include "RenderAvcBatch.h"
#include "Run002VaDecoder.h"
#include "va_renku.h"
#include "RenderMediaVld.h"
#include <va/va_backend.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/hwcontext_vaapi.h>
VAStatus __vaDriverInit_1_22(VADriverContextP);
}
#include <cassert>
#include <cstddef>
#include <cstdarg>
#include <cstdio>
#include <cstring>

using Picture=VAPictureParameterBufferH264;
using Slice=VASliceParameterBufferH264;
static_assert(sizeof(VAPictureH264)==36 && sizeof(Picture)==672);
static_assert(offsetof(Picture,ReferenceFrames)==36 && offsetof(Picture,picture_width_in_mbs_minus1)==612);
static_assert(offsetof(Picture,seq_fields)==620 && offsetof(Picture,pic_init_qp_minus26)==628);
static_assert(offsetof(Picture,pic_fields)==632 && offsetof(Picture,frame_num)==636);
static_assert(sizeof(VAIQMatrixBufferH264)==240 && offsetof(VAIQMatrixBufferH264,va_reserved)==224);
static_assert(sizeof(Slice)==3128 && offsetof(Slice,slice_data_bit_offset)==12);
static_assert(offsetof(Slice,first_mb_in_slice)==14 && offsetof(Slice,slice_type)==16);
static_assert(offsetof(Slice,cabac_init_idc)==20 && offsetof(Slice,slice_qp_delta)==21);
static_assert(offsetof(Slice,RefPicList0)==28 && offsetof(Slice,RefPicList1)==1180);
static_assert(VAPictureParameterBufferType==0 && VAIQMatrixBufferType==1);
static_assert(VASliceParameterBufferType==4 && VASliceDataBufferType==5);
static_assert(offsetof(Slice,luma_log2_weight_denom)==2332 && offsetof(Slice,chroma_log2_weight_denom)==2333);
static_assert(offsetof(Slice,luma_weight_l0_flag)==2334 && offsetof(Slice,chroma_weight_l0_flag)==2464);
static_assert(offsetof(Slice,luma_weight_l0)==2336 && offsetof(Slice,luma_offset_l0)==2400);
static_assert(offsetof(Slice,chroma_weight_l0)==2466 && offsetof(Slice,chroma_offset_l0)==2594);
static renku_va_transport fixture{};
static bool diagnosticOnly=true;

namespace ip { void control(renku_vld_control&); }
#ifdef N150_DESKTOP_MEDIA_FILE
namespace ip { void query(renku_n150_media_caps&); }
#endif
using namespace n150_media;
#ifdef N150_INTEL_MFX
#include "run002_avc_intel.inc"
#include "run002_vcs_intel.inc"
#endif
void checkLowDelay(const renku_vld_part* parts,unsigned count,
	const AvcLayout& l,const uint32_t* w,bool inter)
{
	const auto& p=*reinterpret_cast<const Picture*>(parts[0].address);
	assert(inter==(p.ReferenceFrames[0].picture_id!=VA_INVALID_ID));
	assert(w[13+19]==(inter ? l.referenceVa:l.bo[AvcLayout::Output].va));
	assert(w[AvcBatch::direct+1]==(inter ? l.referenceMvVa:l.bo[AvcLayout::DummyMv].va));
	assert(!inter || w[AvcBatch::direct+37]==unsigned(p.ReferenceFrames[0].TopFieldOrderCnt));
#ifdef N150_INTEL_MFX
	checkAddressPackets(parts,count,l,w,inter);
#endif
	AvcMfx state{};
	memcpy(state.image,w+AvcBatch::firstImage,sizeof(state.image));
	memcpy(state.qm,w+AvcBatch::firstImage+21,sizeof(state.qm));
	const auto* s=w+AvcBatch::slices;
	for (unsigned i=0;i<count;++i) {
		const auto& data=*reinterpret_cast<const Slice*>(parts[2+2*i].address);
		assert(data.slice_type==(inter ? 0u:2u));
		if (inter) {
			assert(s[0]==0x71040008 && !s[1] && s[2]==0x80808000);
			for (unsigned j=3;j<10;++j) assert(s[j]==0x80808080);
#ifdef N150_INTEL_MFX
			mhw_vdbox_mfx_g12_X::MFX_AVC_REF_IDX_STATE_CMD ref;
			memset(ref.ReferenceListEntry,0x80,sizeof(ref.ReferenceListEntry));
			reinterpret_cast<uint8_t*>(ref.ReferenceListEntry)[0]=0;
			assert(!memcmp(&ref,s,sizeof(ref)));
#endif
			s+=10;
			if (p.pic_fields.bits.weighted_pred_flag) {
				const auto pair=[](int16_t w,int16_t o) {
					return uint16_t(w)|(uint32_t(uint16_t(o))<<16);
				};
				const uint32_t values[]={pair(data.luma_weight_l0[0],data.luma_offset_l0[0]),
					pair(data.chroma_weight_l0[0][0],data.chroma_offset_l0[0][0]),
					pair(data.chroma_weight_l0[0][1],data.chroma_offset_l0[0][1])};
				assert(s[0]==0x71050060 && !s[1] && !memcmp(s+2,values,sizeof(values)));
				for (unsigned j=5;j<98;++j) assert(!s[j]);
#ifdef N150_INTEL_MFX
				mhw_vdbox_mfx_g12_X::MFX_AVC_WEIGHTOFFSET_STATE_CMD weight;
				memcpy(weight.Weightoffset,values,sizeof(values));
				assert(!memcmp(&weight,s,sizeof(weight)));
#endif
				s+=98;
			}
		}
		assert(s[0]==0x71030009 && s[1]==data.slice_type
			&& s[2]==(data.luma_log2_weight_denom|(unsigned(data.chroma_log2_weight_denom)<<8)
				|(unsigned(inter)<<16)));
		assert(s[3]>>30==unsigned(inter && p.pic_fields.bits.weighted_pred_flag));
		assert(s[11]==0x71280005 && s[12]==data.slice_data_size);
		memcpy(&state.pairs[i],s,sizeof(state.pairs[i]));
		s+=18;
	}
	assert(s[0]==0x13004083 && s[5]==0x05000000);
#ifdef N150_INTEL_MFX
	checkIntel(parts,count,state,inter);
#endif
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==fixture.fd);
	va_list ap;
	va_start(ap,op);
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
#ifdef N150_DESKTOP_MEDIA_FILE
		if (!diagnosticOnly) ip::query(*caps);
		else
#endif
		*caps=fixture.caps;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		if (diagnosticOnly) {
			assert(q->in.op==RENKU_VLD_LIMITS);
			q->out={42,0,0,0,RENKU_VLD_OK,RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP,3840,2160,0};
		} else ip::control(*q);
	}
	va_end(ap);
	return 0;
}
int main(int argc,char** argv)
{
	assert(argc==2);
	// No actual device.
	av_log_set_level(AV_LOG_QUIET);
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable va{};
	display.vadpy_magic=VA_DISPLAY_MAGIC;
	display.pDriverContext=&driver;
	driver.pDisplayContext=&display;
	driver.vtable=&va;
	driver.native_dpy=&fixture;
	driver.display_type=VA_DISPLAY_RENKU_N150;
	fixture.fd=70000;
	fixture.caps={1,32,0x46d48086,0x80391e50,0,0,0,0};
	assert(__vaDriverInit_1_22(&driver)==VA_STATUS_ERROR_INVALID_DISPLAY && !driver.pDriverData);
	// Only this process-local capture fixture exposes a parser target.
	fixture.caps.capabilities=15;
	fixture.caps.codecs=RENKU_N150_CODEC_H264;
	// The production VA entry point must refuse the two diagnostic bits.
	assert(__vaDriverInit_1_22(&driver)!=VA_STATUS_SUCCESS && !driver.pDriverData);
	fixture.caps.codecs=RENKU_N150_CODEC_AVC_IP_ONLY|RENKU_N150_CODEC_H264;
	assert(__vaDriverInit_1_22(&driver)!=VA_STATUS_SUCCESS && !driver.pDriverData);
	fixture.caps.codecs=RENKU_N150_CODEC_AVC_IP_ONLY;
	diagnosticOnly=false;
	assert(__vaDriverInit_1_22(&driver)==VA_STATUS_SUCCESS);
	assert(!strcmp(driver.str_vendor,"RenkuOS N150 AVC High IP subset"));
	AVFormatContext* format=nullptr;
	assert(avformat_open_input(&format,argv[1],nullptr,nullptr)==0 && format->nb_streams==1);
	const AVCodec* codec=avcodec_find_decoder_by_name("h264");
	auto* ctx=avcodec_alloc_context3(codec);
	assert(ctx && avcodec_parameters_to_context(ctx,format->streams[0]->codecpar)==0);
	ctx->thread_count=1;
	ctx->err_recognition=AV_EF_EXPLODE;
	ctx->hw_device_ctx=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
	assert(ctx->hw_device_ctx);
	auto* api=reinterpret_cast<AVHWDeviceContext*>(ctx->hw_device_ctx->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&display;
	assert(!av_hwdevice_ctx_init(ctx->hw_device_ctx));
	n150_media::VaDecoder gate;
	assert(gate.attach(*ctx,RENKU_N150_CODEC_H264));
	assert(avcodec_open2(ctx,codec,nullptr)==0);
	AVPacket* packet=av_packet_alloc();
	auto* frame=av_frame_alloc();
	unsigned frames=0;
	while (av_read_frame(format,packet)==0) {
		++frames;
		assert(avcodec_send_packet(ctx,packet)==0);
		assert(avcodec_receive_frame(ctx,frame)==0);
		assert(va.vaSyncSurface(&driver,uintptr_t(frame->data[3]))==VA_STATUS_SUCCESS);
		av_packet_unref(packet);
		av_frame_unref(frame);
	}
	assert(frames==22);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&ctx);
	avformat_close_input(&format);
	assert(va.vaTerminate(&driver)==VA_STATUS_SUCCESS);
}
