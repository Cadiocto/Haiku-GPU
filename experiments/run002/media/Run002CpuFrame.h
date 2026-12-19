// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CPU_FRAME_H
#define RENKU_RUN002_CPU_FRAME_H
extern "C" {
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
}

// Existing Media Kit conversion expects CPU planes. Convert only a genuine
// hardware AVFrame from a configured decoder. On any failure leave the
// input and its device reference intact. No hardware backend is selected here.
inline int
Run002EnsureCpuFrame(AVFrame* frame)
{
	if (!frame || frame->width <= 0 || frame->height <= 0)
		return AVERROR(EINVAL);
	const auto* desc = av_pix_fmt_desc_get(AVPixelFormat(frame->format));
	if (!desc)
		return AVERROR(EINVAL);
	if (!(desc->flags & AV_PIX_FMT_FLAG_HWACCEL))
		return 0;
	if (!frame->hw_frames_ctx)
		return AVERROR(EINVAL);
	AVFrame* cpu = av_frame_alloc();
	if (!cpu)
		return AVERROR(ENOMEM);
	int result = av_hwframe_transfer_data(cpu, frame, 0);
	if (result >= 0) {
		const auto* mapped = av_pix_fmt_desc_get(AVPixelFormat(cpu->format));
		if (!mapped || (mapped->flags & AV_PIX_FMT_FLAG_HWACCEL)
			|| cpu->hw_frames_ctx || !cpu->data[0] || cpu->width != frame->width
			|| cpu->height != frame->height)
			result = AVERROR(EINVAL);
	}
	if (result >= 0)
		result = av_frame_copy_props(cpu, frame);
	if (result >= 0) {
		av_frame_unref(frame);
		av_frame_move_ref(frame, cpu);
	}
	av_frame_free(&cpu);
	return result;
}
#endif
