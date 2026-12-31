// SPDX-License-Identifier: MIT
// Real FFmpeg VLD worker + libva provider. The transport is synthetic.
#include "Run002StreamWorker.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <cstdlib>
constexpr unsigned w=128,h=80;
#include "run002_va_transport.inc"

extern "C" int __wrap_av_hwdevice_ctx_create(AVBufferRef** out,AVHWDeviceType type,
	const char* name,AVDictionary*,int)
{
	assert(type==AV_HWDEVICE_TYPE_VAAPI && !strcmp(name,"/dev/misc/n150_render"));
	*out=av_hwdevice_ctx_alloc(type);
	assert(*out);
	auto* api=reinterpret_cast<AVHWDeviceContext*>((*out)->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&TransportDriver::endpoint->display;
	return av_hwdevice_ctx_init(*out);
}

static AVFrame* watched=nullptr;
enum class Fault { None, SurfaceWait, CropWait, MatrixWait, DimensionsWait,
	InvalidCrop, OfferMutation, RetireMutation, CopyMapMutation };
static Fault fault=Fault::None;
static size_t originalCrop=0;
static int originalWidth=0;
static AVColorSpace originalMatrix=AVCOL_SPC_UNSPECIFIED;
static void mutate(AVFrame& input,Fault f)
{
	originalCrop=input.crop_right;
	originalWidth=input.width;
	originalMatrix=input.colorspace;
	switch (f) {
		case Fault::SurfaceWait:
			input.data[3]=reinterpret_cast<uint8_t*>(uintptr_t(input.data[3])+1); break;
		case Fault::InvalidCrop: input.crop_right=size_t(input.width); break;
		case Fault::CropWait:
		case Fault::OfferMutation:
		case Fault::CopyMapMutation: input.crop_right^=size_t(1); break;
		case Fault::DimensionsWait: input.width-=2; break;
		case Fault::MatrixWait:
		case Fault::RetireMutation: input.colorspace=input.colorspace==AVCOL_SPC_BT709
			? AVCOL_SPC_SMPTE170M:AVCOL_SPC_BT709; break;
		default: assert(false);
	}
}
static void restore(AVFrame& input)
{
	input.data[3]=input.buf[0]->data;
	input.crop_right=originalCrop;
	input.width=originalWidth;
	input.colorspace=originalMatrix;
}
extern "C" int __real_avcodec_receive_frame(AVCodecContext*,AVFrame*);
extern "C" int __wrap_avcodec_receive_frame(AVCodecContext* codec,AVFrame* frame)
{
	int rc=__real_avcodec_receive_frame(codec,frame);
	if (!rc && frame->format==AV_PIX_FMT_VAAPI) {
		watched=frame;
		if (fault==Fault::InvalidCrop) mutate(*watched,fault);
	}
	return rc;
}
extern "C" VAStatus __real_vaSyncSurface2(VADisplay,VASurfaceID,uint64_t);
extern "C" VAStatus __wrap_vaSyncSurface2(VADisplay display,VASurfaceID id,uint64_t timeout)
{
	const auto rc=__real_vaSyncSurface2(display,id,timeout);
	if (watched && (fault==Fault::SurfaceWait || fault==Fault::CropWait
		|| fault==Fault::MatrixWait || fault==Fault::DimensionsWait)) {
		assert(rc==VA_STATUS_SUCCESS && uintptr_t(watched->data[3])==id);
		mutate(*watched,fault);
	}
	return rc;
}
extern "C" VAStatus __real_vaMapBuffer(VADisplay,VABufferID,void**);
extern "C" VAStatus __wrap_vaMapBuffer(VADisplay display,VABufferID id,void** output)
{
	const auto rc=__real_vaMapBuffer(display,id,output);
	if (fault==Fault::CopyMapMutation && watched) {
		assert(rc==VA_STATUS_SUCCESS && *output);
		// Mutate right crop only: the old copy still reads inside the
		// allocated surface, so this negative test never seeks OOB data.
		mutate(*watched,fault);
		fprintf(stderr,"FRAME_IDENTITY_MAP_MUTATION\n");
	}
	return rc;
}

struct Borrower {
	n150_stream::Decoder& decoder;
	unsigned offers=0,acks=0;
	void blocked()
	{
		assert(!decoder.closeSurfaces() && !decoder.retireSurface(*this));
		assert(decoder.receiveSurface(*this)==AVERROR(EINVAL));
		assert(decoder.sendSurfacePacket(nullptr)==AVERROR(EINVAL));
	}
	bool offer(VADisplay display,AVFrame& input,int64_t stamp)
	{
		assert(display==&TransportDriver::endpoint->display && &input==watched && !stamp);
		++offers;
		blocked();
		if (fault==Fault::OfferMutation) mutate(input,fault);
		return true;
	}
	bool retired(const AVFrame& input)
	{
		assert(&input==watched && input.buf[0]);
		++acks;
		blocked();
		if (fault==Fault::RetireMutation) {
			// Deliberately model a buggy callback changing metadata in the
			// producer's frame while acknowledging a successful release.
			mutate(*watched,fault);
			return true;
		}
		return acks>1;
	}
};

static void exercise(const char* path,Fault injected)
{
	TransportDriver driver(VAProfileH264High,false);
	AVFormatContext* file=nullptr;
	assert(!avformat_open_input(&file,path,nullptr,nullptr));
	assert(!avformat_find_stream_info(file,nullptr) && file->nb_streams==1);
	auto* stream=file->streams[0];
	auto* codec=avcodec_alloc_context3(avcodec_find_decoder_by_name("h264"));
	assert(codec && !avcodec_parameters_to_context(codec,stream->codecpar));
	codec->pkt_timebase={1,1000000};
	auto* packet=av_packet_alloc();
	{
		n150_stream::Decoder decoder;
		Borrower receiver{decoder},other{decoder};
		assert(!decoder.openSurfaces(*codec));
		fault=injected;
		watched=nullptr;
		int rc;
		while ((rc=decoder.receiveSurface(receiver))==AVERROR(EAGAIN)) {
			assert(av_read_frame(file,packet)==0);
			av_packet_rescale_ts(packet,stream->time_base,codec->pkt_timebase);
			assert(!decoder.sendSurfacePacket(packet));
			av_packet_unref(packet);
		}
		fprintf(stderr,"FRAME_IDENTITY_CASE case=%u rc=%d waits=%u offers=%u\n",
			unsigned(injected),rc,driver.waits,receiver.offers);
		assert(watched && driver.waits==unsigned(injected!=Fault::InvalidCrop) && !driver.reads);
		if (injected==Fault::RetireMutation) {
			assert(!rc && receiver.offers==1 && !decoder.retireSurface(receiver) && receiver.acks==1);
			restore(*watched);
			// A successful downstream release with ambiguous frame identity
			// is terminal; never invoke its callback a second time.
			assert(!decoder.retireSurface(receiver) && receiver.acks==1);
			assert(!decoder.closeSurfaces() && decoder.sendSurfacePacket(nullptr)==AVERROR(EINVAL));
		} else if (injected!=Fault::None) {
			const int expected=injected==Fault::InvalidCrop ? AVERROR_INVALIDDATA:AVERROR(EIO);
			assert(rc==expected && receiver.offers==unsigned(injected==Fault::OfferMutation) && !receiver.acks);
			restore(*watched);
			assert(!decoder.closeSurfaces() && decoder.receiveSurface(receiver)==AVERROR(EINVAL));
			assert(!decoder.retireSurface(receiver) && !receiver.acks);
		} else {
			assert(!rc && receiver.offers==1 && !decoder.retireSurface(other));
			auto* pool=reinterpret_cast<AVHWFramesContext*>(watched->hw_frames_ctx->data);
			auto* targets=static_cast<AVVAAPIFramesContext*>(pool->hwctx);
			const auto old=targets->surface_ids[0];
			targets->surface_ids[0]=VA_INVALID_SURFACE;
			assert(!decoder.retireSurface(receiver) && !receiver.acks);
			targets->surface_ids[0]=old;
			assert(!decoder.retireSurface(receiver) && receiver.acks==1 && watched->buf[0]);
			assert(decoder.retireSurface(receiver) && receiver.acks==2 && !watched->buf[0]);
			assert(!decoder.retireSurface(receiver) && decoder.closeSurfaces());
		}
		watched=nullptr;
	}
	assert(!driver.context && driver.freed==driver.allocated);
	av_packet_free(&packet);
	avcodec_free_context(&codec);
	avformat_close_input(&file);
}

int main(int argc,char** argv)
{
	if (argc==2 && (!strcmp(argv[1],"--copyback") || !strcmp(argv[1],"--copyback-mutate"))) {
		TransportDriver driver(VAProfileVP9Profile0,false);
		fault=!strcmp(argv[1],"--copyback-mutate") ? Fault::CopyMapMutation:Fault::None;
		const int rc=n150_stream::copyStream(n150_stream::Connection::CopyVp9_8);
		assert(!driver.context && driver.freed==driver.allocated && driver.waits==1 && driver.reads==1);
		return rc;
	}
	assert(argc==2 || argc==3);
	if (argc==3) {
		const int selected=atoi(argv[2]);
		assert(selected>=0 && selected<=int(Fault::RetireMutation));
		exercise(argv[1],Fault(selected));
		return 0;
	}
	transportControls();
	for (const auto f : {Fault::None,Fault::SurfaceWait,Fault::CropWait,Fault::MatrixWait,
		Fault::DimensionsWait,Fault::InvalidCrop,Fault::OfferMutation,Fault::RetireMutation})
		exercise(argv[1],f);
	puts("PASS VLD worker rejects reentrant offer/retire, foreign ack, pool drift, invalid crop and frame metadata changes during WAIT/offer/retire; SYNTHETIC=1 VCS=NOT_RUN");
}
