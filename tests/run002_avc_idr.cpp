// SPDX-License-Identifier: MIT
// Capture one FFmpeg VA parameter sequence at the private DSO's ioctl
// boundary. The fixture rejects SUBMIT, produces no completion or pixels
// and never opens a device. No actual provider or kernel caps are changed.
#include "RenderAvcMfx.h"
#include <vector>
#include <memory>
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

using Queue=n150_media::AvcIdrQueue;
using Result=Queue::Result;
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
static renku_va_transport fixture{};
static unsigned received,expectedSlices,total,negatives;
static Queue::Binding binding{};

#ifdef N150_INTEL_MFX
#include "run002_avc_intel.inc"
#endif
void testSession(const renku_vld_control&,const Queue::Binding&,const n150_media::AvcMfx&);

static void inspect(const renku_vld_control& q)
{
	const auto& x=q.in;
	assert(x.count==2*expectedSlices+2);
	auto* parts=reinterpret_cast<renku_vld_part*>(x.address);
	for (unsigned i=3;i<x.count;i+=2) total+=parts[i].bytes;
	std::vector<uint8_t> arena(total+32,0xc3);
	auto queue=std::make_unique<Queue>(binding,arena.data()+16,total);
	auto copy=[](void* dst,uint64_t src,size_t len) {
		memcpy(dst,reinterpret_cast<void*>(src),len);
		return true;
	};
	const auto reject=[&](Result result,const renku_vld_control& control) {
		assert(queue->stage(control,copy)==result && !queue->front() && !queue->nal(0));
		++negatives;
	};
	auto bad=q;
	++bad.in.owner; reject(Result::BindingError,bad);
	bad=q; ++bad.in.context; reject(Result::BindingError,bad);
	bad=q; ++bad.in.sequence; reject(Result::Sequence,bad);
	bad=q; bad.in.target=UINT32_MAX; reject(Result::BindingError,bad);
	bad=q; bad.in.profile=RENKU_HEVC_MAIN; reject(Result::Layout,bad);
	bad=q; bad.in.address=UINT64_MAX; reject(Result::Layout,bad);
	bad=q; bad.out.result=RENKU_VLD_OK; reject(Result::Layout,bad);
	bad=q; --bad.in.bytes; reject(Result::Layout,bad);
	bad=q; bad.in.count=UINT32_MAX; reject(Result::Layout,bad);
	auto tiny=std::make_unique<Queue>(binding,arena.data()+16,total-1);
	assert(tiny->stage(q,copy)==Result::Capacity && !tiny->front()); ++negatives;
	for (unsigned stop=0;stop<=x.count;++stop) {
		unsigned index=0;
		const auto fault=[&](void* dst,uint64_t src,size_t len) {
			if (index++==stop) {
				copy(dst,src,len/2);
				return false;
			}
			return copy(dst,src,len);
		};
		assert(queue->stage(q,fault)==Result::Copy && !queue->front());
		++negatives;
	}
	const auto flip=[&](unsigned part,unsigned byte,uint8_t mask,Result result) {
		assert(part<x.count && byte<parts[part].bytes);
		auto* data=reinterpret_cast<uint8_t*>(parts[part].address);
		data[byte]^=mask;
		reject(result,q);
		data[byte]^=mask;
	};
	flip(0,0,1,Result::Picture); // mismatched private target
	flip(0,8,2,Result::Picture); // top field
	flip(0,36,1,Result::Reference);
	flip(0,612,1,Result::Picture);
	flip(0,616,1,Result::Picture);
	flip(0,620,2,Result::Picture); // wrong chroma
	flip(0,624,1,Result::Picture); // slice groups
	flip(0,632,32,Result::Picture); // field picture
	flip(0,636,1,Result::Picture); // nonzero IDR frame number
	flip(1,223,reinterpret_cast<uint8_t*>(parts[1].address)[223],Result::Matrix);
	flip(2,0,1,Result::SliceFields);
	flip(2,4,1,Result::SliceFields);
	flip(2,8,1,Result::SliceFields);
	flip(2,12,1,Result::Bitstream);
	flip(2,14,1,Result::Bitstream);
	flip(2,16,1,Result::SliceFields);
	flip(2,21,1,Result::Bitstream);
	flip(2,22,4,Result::SliceFields);
	flip(2,28,1,Result::Reference);
	flip(2,1180+31*36+8,1,Result::Reference);
	flip(3,0,4,Result::Bitstream); // non-IDR NAL
	flip(3,0,128,Result::Bitstream);
	flip(x.count-1,1,128,Result::Bitstream);
	// A start code inside a length-delimited NAL cannot be passed through.
	auto* first=reinterpret_cast<uint8_t*>(parts[3].address);
	uint8_t restore[4];
	assert(parts[3].bytes>16);
	memcpy(restore,first+12,4);
	memset(first+12,0,4);
	reject(Result::Bitstream,q);
	first[14]=3; first[15]=4;
	reject(Result::Bitstream,q);
	memcpy(first+12,restore,4);
	// Mutating the descriptor list after its snapshot must not redirect
	// any subsequent read. Count independent copies of all wire objects.
	unsigned copies=0;
	const auto saved=parts[3].address;
	const auto changing=[&](void* dst,uint64_t src,size_t len) {
		const bool ok=copy(dst,src,len);
		if (!copies++) parts[3].address=0;
		return ok;
	};
	assert(queue->stage(q,changing)==Result::Staged && copies==x.count+1);
	parts[3].address=saved;
	const auto* frame=queue->front();
	assert(frame && frame->target==x.target && frame->bytes==total
		&& frame->count==expectedSlices && !queue->nal(frame->count));
	unsigned macroblocks=0,bytes=0;
	for (unsigned i=0;i<frame->count;++i) {
		const auto& s=frame->slices[i];
		const auto& p=parts[3+i*2];
		assert(s.firstMb==macroblocks && s.mbCount && s.offset==bytes && s.bytes==p.bytes);
		assert(!memcmp(queue->nal(i),reinterpret_cast<void*>(p.address),p.bytes));
		macroblocks+=s.mbCount;
		bytes+=s.bytes;
	}
	assert(macroblocks==(binding.width/16)*(binding.height/16) && bytes==total);
	n150_media::AvcMfx commands{};
	assert(commands.encode(*queue));
	const auto& pic=*reinterpret_cast<const Picture*>(parts[0].address);
	const auto& img=commands.image;
	assert(img[0]==0x71000013 && img[1]==macroblocks);
	assert(img[2]==(pic.picture_width_in_mbs_minus1|(unsigned(pic.picture_height_in_mbs_minus1)<<16)));
	assert(((img[3]>>16)&31)==(pic.chroma_qp_index_offset&31u));
	assert(((img[3]>>24)&31)==(pic.second_chroma_qp_index_offset&31u));
	assert(((img[4]>>7)&1)==pic.pic_fields.bits.entropy_coding_mode_flag);
	assert((img[13]&255)==uint8_t(pic.pic_init_qp_minus26));
	assert(((img[14]>>2)&3)==pic.seq_fields.bits.pic_order_cnt_type);
	assert((img[14]>>24)==pic.seq_fields.bits.log2_max_pic_order_cnt_lsb_minus4);
	const auto* iq=reinterpret_cast<const uint8_t*>(parts[1].address);
	for (unsigned i=0,n=0;i<4;i++) {
		const auto& m=commands.qm[i];
		const unsigned size=i<2 ? 48 : 64;
		assert(m[0]==0x70070010 && m[1]==i && !memcmp(m+2,iq+n,size));
		if (i<2) for (unsigned j=14;j<18;++j) assert(!m[j]);
		n+=size;
	}
	for (unsigned i=0,offset=0;i<frame->count;++i) {
		const auto& s=*reinterpret_cast<const Slice*>(parts[2+2*i].address);
		const auto& pair=commands.pairs[i];
		const unsigned bits=pic.pic_fields.bits.entropy_coding_mode_flag ?
			((s.slice_data_bit_offset+7u)/8)*8 : s.slice_data_bit_offset;
		const bool last=i+1==frame->count;
		assert(pair.slice[0]==0x71030009 && pair.slice[1]==2);
		assert(((pair.slice[3]>>16)&63)==unsigned(26+pic.pic_init_qp_minus26+s.slice_qp_delta));
		assert((pair.slice[4]&32767)==s.first_mb_in_slice && (pair.slice[6]>>19)==last);
		assert(pair.bsd[0]==0x71280005 && pair.bsd[1]==s.slice_data_size && pair.bsd[2]==offset);
		assert((pair.bsd[4]>>16)*8+(pair.bsd[4]&7)==bits && !!(pair.bsd[4]&8)==last);
		offset+=s.slice_data_size;
	}
#ifdef N150_INTEL_MFX
	checkIntel(parts,frame->count,commands);
#endif
	testSession(q,binding,commands);
	first[0]^=128;
	assert(queue->nal(0)[0]!=first[0]);
	first[0]^=128;
	assert(queue->stage(q,copy)==Result::Busy);
	assert(!queue->discard(x.owner,x.context,x.sequence+1,x.target) && queue->front());
	assert(queue->discard(x.owner,x.context,x.sequence,x.target) && !queue->front());
	reject(Result::Sequence,q);
	for (unsigned i=0;i<arena.size();++i)
		assert(arena[i]==(i<16 || i>=total+16 ? 0xc3 : 0));
}

static int control(renku_vld_control& q)
{
	const auto& x=q.in;
	if (x.op==RENKU_VLD_LIMITS) {
		q.out={7,0,0,0,RENKU_VLD_OK,RENKU_AVC_HIGH,4096,4096,0};
		return 0;
	}
	if (x.op==RENKU_VLD_BIND) {
		assert(x.profile==RENKU_AVC_HIGH && x.count && x.count<=RENKU_VLD_MAX_TARGETS);
		assert(x.bytes==x.count*4);
		binding={7,12,0,x.width,x.height,x.count,{}};
		memcpy(binding.targets,reinterpret_cast<void*>(x.address),x.bytes);
		q.out={7,12,0,0,RENKU_VLD_OK,0,0,0,0};
		return 0;
	}
	assert(x.op==RENKU_VLD_SUBMIT);
	++received;
	inspect(q);
	return -1;
}

extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==fixture.fd);
	va_list ap;
	va_start(ap,op);
	int status=0;
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
		*caps=fixture.caps;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		status=control(*q);
	}
	va_end(ap);
	return status;
}
int main(int argc,char** argv)
{
	assert(argc==3);
	expectedSlices=unsigned(atoi(argv[2]));
	// A refused SUBMIT intentionally makes the VA driver fail closed.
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
	assert(__vaDriverInit_1_22(&driver)==VA_STATUS_SUCCESS);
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
	assert(av_read_frame(format,packet)==0 && packet->flags&AV_PKT_FLAG_KEY);
	const int sent=avcodec_send_packet(ctx,packet);
	const int error=sent<0 ? sent : avcodec_receive_frame(ctx,frame);
	assert(error<0 && !frame->buf[0] && received==1);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&ctx);
	avformat_close_input(&format);
	assert(va.vaTerminate(&driver)==VA_STATUS_ERROR_OPERATION_FAILED);
	printf("PASS AVC High IDR %ux%u slices=%u NAL=%u negatives=%u "
		"VA_submit=REFUSED WAIT=0 READ=0 VCS=NOT_RUN\n",
		binding.width,binding.height,expectedSlices,total,negatives);
}
