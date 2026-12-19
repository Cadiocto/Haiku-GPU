// SPDX-License-Identifier: MIT
// Read-only enumeration: never initialize a graphics device or a decoder.
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
}
#include <stdio.h>

int main()
{
	bool haveVaapi = false;
	for (auto type = av_hwdevice_iterate_types(AV_HWDEVICE_TYPE_NONE);
			type != AV_HWDEVICE_TYPE_NONE; type = av_hwdevice_iterate_types(type)) {
		const char* name = av_hwdevice_get_type_name(type);
		printf("compiled_device=%s\n",name ? name : "unknown");
		haveVaapi |= type == AV_HWDEVICE_TYPE_VAAPI;
	}
	printf("runtime_avcodec=%u vaapi_device_type_compiled=%u\n",avcodec_version(),unsigned(haveVaapi));
	const struct { AVCodecID id; const char* name; } targets[] = {
		{AV_CODEC_ID_H264,"H264"}, {AV_CODEC_ID_HEVC,"HEVC"},
		{AV_CODEC_ID_VP9,"VP9"}, {AV_CODEC_ID_AV1,"AV1"},
	};
	for (const auto& target : targets) {
		void* iterator = nullptr;
		unsigned vaapiContext = 0, vaapiFrames = 0, decoders = 0;
		while (const auto* decoder = av_codec_iterate(&iterator)) {
			if (!av_codec_is_decoder(decoder) || decoder->id != target.id) continue;
			++decoders;
			for (int i = 0; const AVCodecHWConfig* cfg = avcodec_get_hw_config(decoder,i); ++i) {
				if (cfg->device_type != AV_HWDEVICE_TYPE_VAAPI) continue;
				const char* name = av_get_pix_fmt_name(cfg->pix_fmt);
				printf("codec=%s decoder=%s surface=%s methods=0x%x\n",target.name,
					decoder->name,name ? name : "unknown",unsigned(cfg->methods));
				vaapiContext += (cfg->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX) != 0;
				vaapiFrames += (cfg->methods & AV_CODEC_HW_CONFIG_METHOD_HW_FRAMES_CTX) != 0;
			}
		}
		printf("codec=%s decoders=%u vaapi_device_context_paths=%u vaapi_frames_paths=%u\n",
			target.name,decoders,vaapiContext,vaapiFrames);
	}
	puts("device_initialized=0 decoder_opened=0 hardware_decode_executed=0");
	return ferror(stdout) ? 1 : 0;
}
