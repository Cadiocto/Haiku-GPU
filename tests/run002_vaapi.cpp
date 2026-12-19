// SPDX-License-Identifier: MIT
// Use real FFmpeg headers, but controlled functions; no device is opened.
#include "../experiments/run002/media/Run002Vaapi.h"
#include <cassert>
#include <cstdio>
static bool compiled, config, failCreate, stillSetsRef;
static unsigned creates, frees;
static AVBufferRef ref;
static AVPixelFormat preferred=AV_PIX_FMT_YUV420P;
extern "C" const AVPixFmtDescriptor* av_pix_fmt_desc_get(enum AVPixelFormat f)
{
	static const AVPixFmtDescriptor hw=[] {
		AVPixFmtDescriptor d{}; d.flags=AV_PIX_FMT_FLAG_HWACCEL; return d;
	}();
	static const AVPixFmtDescriptor sw{};
	if (f==AV_PIX_FMT_NV12 || f==AV_PIX_FMT_YUV420P || f==AV_PIX_FMT_P010LE) return &sw;
	if (f==AV_PIX_FMT_VAAPI || f==AV_PIX_FMT_CUDA) return &hw;
	return nullptr;
}
extern "C" enum AVHWDeviceType av_hwdevice_iterate_types(enum AVHWDeviceType prev)
{
	return compiled && prev==AV_HWDEVICE_TYPE_NONE ? AV_HWDEVICE_TYPE_VAAPI : AV_HWDEVICE_TYPE_NONE;
}
extern "C" const AVCodecHWConfig* avcodec_get_hw_config(const AVCodec*,int i)
{
	static const AVCodecHWConfig hw{AV_PIX_FMT_VAAPI,AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX,AV_HWDEVICE_TYPE_VAAPI};
	return config && i==0 ? &hw : nullptr;
}
extern "C" int av_hwdevice_ctx_create(AVBufferRef** out,enum AVHWDeviceType type,const char* node,
	AVDictionary*,int flags)
{
	assert(node && type==AV_HWDEVICE_TYPE_VAAPI && flags==0);
	++creates;
	if (!failCreate || stillSetsRef) *out=&ref;
	return failCreate ? -1 : 0;
}
extern "C" void av_buffer_unref(AVBufferRef** buffer)
{
	if (*buffer) { assert(*buffer==&ref); ++frees; }
	*buffer=nullptr;
}
extern "C" enum AVPixelFormat avcodec_default_get_format(AVCodecContext*,const enum AVPixelFormat*)
{
	return preferred;
}
int main()
{
	AVCodecContext ctx{};
	AVCodec codec{};
	ctx.get_format=avcodec_default_get_format;
	codec.id=AV_CODEC_ID_H264;
	assert(!Run002ConfigureVaapi(&ctx,&codec,nullptr) && creates==0);
	assert(!Run002ConfigureVaapi(&ctx,&codec,"test") && creates==0);
	compiled=true;
	assert(!Run002ConfigureVaapi(&ctx,&codec,"test") && creates==0);
	config=true;
	failCreate=true;
	stillSetsRef=true;
	assert(!Run002ConfigureVaapi(&ctx,&codec,"test") && creates==1 && frees==1
		&& !ctx.hw_device_ctx && ctx.get_format==avcodec_default_get_format);
	failCreate=false;
	const AVPixelFormat both[]{AV_PIX_FMT_VAAPI,AV_PIX_FMT_YUV420P,AV_PIX_FMT_NONE};
	const AVPixelFormat sw[]{AV_PIX_FMT_YUV420P,AV_PIX_FMT_NONE};
	const AVCodecID video[]{AV_CODEC_ID_H264,AV_CODEC_ID_HEVC,AV_CODEC_ID_VP9,AV_CODEC_ID_AV1};
	for(auto id:video) {
		codec.id=id;
		assert(Run002ConfigureVaapi(&ctx,&codec,"test") && ctx.hw_device_ctx);
		assert(ctx.get_format(&ctx,both)==AV_PIX_FMT_VAAPI);
		assert(ctx.get_format(&ctx,sw)==AV_PIX_FMT_YUV420P);
		const AVPixelFormat retry[]{AV_PIX_FMT_CUDA,AV_PIX_FMT_P010LE,AV_PIX_FMT_NONE};
		const AVPixelFormat onlyOtherHw[]{AV_PIX_FMT_CUDA,AV_PIX_FMT_NONE};
		preferred=AV_PIX_FMT_CUDA;
		assert(ctx.get_format(&ctx,retry)==AV_PIX_FMT_P010LE);
		assert(ctx.get_format(&ctx,onlyOtherHw)==AV_PIX_FMT_NONE);
		preferred=AV_PIX_FMT_YUV420P;
		assert(!Run002ConfigureVaapi(&ctx,&codec,"test"));
		av_buffer_unref(&ctx.hw_device_ctx);
		ctx.get_format=avcodec_default_get_format;
	}
	codec.id=AV_CODEC_ID_MPEG2VIDEO;
	assert(!Run002ConfigureVaapi(&ctx,&codec,"test") && creates==5 && frees==5);
	puts("PASS: optional VAAPI adapter, stock-absent backend, release on failure, four supported codec negotiation paths (no device)");
}
