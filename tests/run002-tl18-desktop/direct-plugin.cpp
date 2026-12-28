// SPDX-License-Identifier: MIT
#include "Run002StreamClient.h"
#include "Run002Vaapi.h"
#include "Run002VideoPump.h"
#include "Run002CpuFrame.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#define TRACE(...) ((void)0)
using int64=int64_t;
struct media_decode_info {};
#include "harness.inc"

static AVCodecDecoder decoder;
extern "C" bool open_stream(const char* path,const char* name)
{
	auto& d=decoder;
	assert(!avformat_open_input(&d.input,path,nullptr,nullptr));
	assert(!avformat_find_stream_info(d.input,nullptr) && d.input->nb_streams==1);
	d.fCodec=d.fContextCodec=avcodec_find_decoder_by_name(name);
	d.fCodecContext=avcodec_alloc_context3(d.fCodec);
	assert(!avcodec_parameters_to_context(d.fCodecContext,d.input->streams[0]->codecpar));
	d.fCodecContext->pkt_timebase={1,1000000};
	auto* format=&d.fInputFormat;
	auto* codecParams=d.input->streams[0]->codecpar;
#include "colors.inc"
	d.fCodecContext->colorspace=AVCOL_SPC_UNSPECIFIED;
	d.fCodecContext->color_range=AVCOL_RANGE_UNSPECIFIED;
	d.fCodecContext->color_primaries=AVCOL_PRI_UNSPECIFIED;
	d.fCodecContext->color_trc=AVCOL_TRC_UNSPECIFIED;
	d.fCodecContext->chroma_sample_location=AVCHROMA_LOC_UNSPECIFIED;
	return d._OpenVideoCodec()==B_OK && !avcodec_is_open(d.fCodecContext);
}
extern "C" void negotiate(bool seek)
{
	auto& d=decoder;
	assert(d.fCodecContext->colorspace==AVCOL_SPC_BT709
		&& d.fCodecContext->color_primaries==AVCOL_PRI_BT709
		&& d.fCodecContext->color_trc==AVCOL_TRC_BT709);
	if (seek) {
		assert(!av_seek_frame(d.input,0,0,AVSEEK_FLAG_BACKWARD));
		assert(d.fRun002Stream.seek(*d.fCodecContext));
	}
	assert(d._ResetTempPacket());
	assert(d._DecodeNextVideoFrame()==B_OK && d.fRun002Stream.pending());
}
extern "C" int64_t frame(void* data)
{
	auto& d=decoder;
	media_header h{};
	int64_t count=0;
	auto status=d._DecodeVideo(data,&count,&h,nullptr);
	if (status!=B_OK) {
		assert(!count);
		return status==B_LAST_BUFFER_ERROR ? -1:-2;
	}
	assert(count==1 && h.size_used==0 && !d.fRun002Stream.pending());
	assert(!d.fRawDecodedPicture->buf[0] && !d.fRawDecodedPicture->data[0]);
	assert(d.fRawDecodedPicture->format==AV_PIX_FMT_NONE && !d.fRun002Stream.downloaded());
	return h.start_time;
}
extern "C" void close_stream()
{
	assert(decoder.fRun002Stream.frames()==16 && !decoder.fRun002Stream.downloaded());
	assert(decoder.fRun002Stream.stop());
}

extern "C" void check_v1()
{
	auto& d=decoder;
	assert(!av_seek_frame(d.input,0,0,AVSEEK_FLAG_BACKWARD));
	assert(!setenv("RENKU_N150_PRIVATE_VA","1",1));
	assert(d._OpenVideoCodec()==B_OK && d._ResetTempPacket());
	auto& client=d.fRun002Stream;
	for (unsigned i=0;i<16;++i) {
		assert(d._DecodeNextVideoFrame()==B_OK && !client.pending());
		const auto& frame=*d.fRawDecodedPicture;
		assert(frame.format==AV_PIX_FMT_NV12 && frame.data[0] && frame.data[1]);
	}
	assert(d._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR);
	assert(client.frames()==16 && client.downloaded()==16*128*80*3/2 && client.stop());
	puts("V1 regression frames=16 NV12 PASS");
}
