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
static bool changed=false;
extern "C" int __real_avcodec_receive_frame(AVCodecContext*,AVFrame*);
extern "C" int __wrap_avcodec_receive_frame(AVCodecContext* codec,AVFrame* frame)
{
	int rc=__real_avcodec_receive_frame(codec,frame);
	if (!rc && frame->format==AV_PIX_FMT_VAAPI) watched=frame;
	return rc;
}
extern "C" VAStatus __real_vaSyncSurface2(VADisplay,VASurfaceID,uint64_t);
extern "C" VAStatus __wrap_vaSyncSurface2(VADisplay display,VASurfaceID id,uint64_t timeout)
{
	const auto rc=__real_vaSyncSurface2(display,id,timeout);
	if (changed && watched) {
		assert(rc==VA_STATUS_SUCCESS && uintptr_t(watched->data[3])==id);
		watched->data[3]=reinterpret_cast<uint8_t*>(uintptr_t(id)+1);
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
		return true;
	}
	bool retired(const AVFrame& input)
	{
		assert(&input==watched && input.buf[0]);
		++acks;
		blocked();
		return acks>1;
	}
};

static void exercise(const char* path,bool duringWait)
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
		changed=duringWait;
		watched=nullptr;
		int rc;
		while ((rc=decoder.receiveSurface(receiver))==AVERROR(EAGAIN)) {
			assert(av_read_frame(file,packet)==0);
			av_packet_rescale_ts(packet,stream->time_base,codec->pkt_timebase);
			assert(!decoder.sendSurfacePacket(packet));
			av_packet_unref(packet);
		}
		assert(watched && driver.waits==1 && !driver.reads);
		if (duringWait) {
			assert(rc==AVERROR(EIO) && !receiver.offers && !receiver.acks);
			watched->data[3]=watched->buf[0]->data;
			assert(!decoder.closeSurfaces() && decoder.receiveSurface(receiver)==AVERROR(EINVAL));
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
	assert(argc==2);
	transportControls();
	exercise(argv[1],false);
	exercise(argv[1],true);
	puts("PASS VLD worker rejects reentrant offer/retire, foreign ack, pool drift and target change during WAIT");
}
