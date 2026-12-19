// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VAAPI_H
#define RENKU_RUN002_VAAPI_H
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
}

inline AVPixelFormat
Run002ChooseVideoFormat(AVCodecContext* codec, const AVPixelFormat* choices)
{
	if (codec->hw_device_ctx) {
		for (auto* p = choices; *p != AV_PIX_FMT_NONE; ++p)
			if (*p == AV_PIX_FMT_VAAPI) return *p;
	}
	// This adapter only negotiates VAAPI. On VA re-negotiation (e.g. after
	// failed hw_frames initialization), don't accidentally pick a different
	// hardware backend from the fallback list with our VA device attached.
	const auto preferred=avcodec_default_get_format(codec,choices);
	const auto usable=[](AVPixelFormat format) {
		const auto* info=av_pix_fmt_desc_get(format);
		return info && !(info->flags&AV_PIX_FMT_FLAG_HWACCEL);
	};
	for (auto* p=choices; *p!=AV_PIX_FMT_NONE; ++p)
		if (*p==preferred && usable(*p)) return *p;
	for (auto* p=choices; *p!=AV_PIX_FMT_NONE; ++p)
		if (usable(*p)) return *p;
	return AV_PIX_FMT_NONE;
}

// Opt-in device, only for the existing supported AVFrame transfer path.
// The device must be a working native VA backend; linking libavutil or
// seeing a codec name alone is not a hardware capability.
inline bool
Run002ConfigureVaapi(AVCodecContext* ctx, const AVCodec* codec, const char* node)
{
	if (!ctx || !codec || !node || !node[0] || ctx->hw_device_ctx || ctx->hw_frames_ctx
		|| ctx->get_format != avcodec_default_get_format)
		return false;
	switch (codec->id) {
		case AV_CODEC_ID_H264:
		case AV_CODEC_ID_HEVC:
		case AV_CODEC_ID_VP9:
		case AV_CODEC_ID_AV1:
			break;
		default:
			return false;
	}
	bool enabled = false;
	for (auto t = av_hwdevice_iterate_types(AV_HWDEVICE_TYPE_NONE);
		t != AV_HWDEVICE_TYPE_NONE; t = av_hwdevice_iterate_types(t))
		if (t == AV_HWDEVICE_TYPE_VAAPI) { enabled = true; break; }
	if (!enabled) return false;
	for (int i = 0; const AVCodecHWConfig* cfg = avcodec_get_hw_config(codec,i); ++i) {
		if (cfg->device_type != AV_HWDEVICE_TYPE_VAAPI || cfg->pix_fmt != AV_PIX_FMT_VAAPI
			|| !(cfg->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX)) continue;
		AVBufferRef* device = nullptr;
		if (av_hwdevice_ctx_create(&device,AV_HWDEVICE_TYPE_VAAPI,node,nullptr,0) < 0
			|| !device) {
			av_buffer_unref(&device);
			return false;
		}
		ctx->hw_device_ctx = device;
		ctx->get_format = Run002ChooseVideoFormat;
		return true;
	}
	return false;
}
#endif
