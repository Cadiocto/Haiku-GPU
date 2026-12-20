// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CPU_FRAME_H
#define RENKU_RUN002_CPU_FRAME_H
#include <stdint.h>
#include <stddef.h>
extern "C" {
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/hwcontext.h>
#include <libavutil/pixdesc.h>
}

// Copyback only promises CPU formats supported by the experimental
// converter. Negative pitch is valid FFmpeg but not our consumer contract.
inline bool
Run002CpuPlanes(AVFrame* frame)
{
	unsigned bytes, chromaComponents, planes;
	switch (frame->format) {
		case AV_PIX_FMT_YUV420P:
		case AV_PIX_FMT_YUVJ420P: bytes = 1; chromaComponents = 1; planes = 3; break;
		case AV_PIX_FMT_NV12: bytes = 1; chromaComponents = 2; planes = 2; break;
		case AV_PIX_FMT_YUV420P10LE: bytes = 2; chromaComponents = 1; planes = 3; break;
		case AV_PIX_FMT_P010LE: bytes = 2; chromaComponents = 2; planes = 2; break;
		default: return false;
	}
	if (frame->width <= 0 || frame->height <= 0)
		return false;
	const uint64_t w = frame->width, h = frame->height;
	uintptr_t starts[3]{}, ends[3]{};
	for (unsigned p = 0; p < planes; ++p) {
		const uint64_t row = bytes * (p ? ((w + 1) / 2) * chromaComponents : w);
		const uint64_t rows = p ? (h + 1) / 2 : h;
		const int stride = frame->linesize[p];
		if (!frame->data[p] || stride <= 0 || uint64_t(stride) < row)
			return false;
		const uint64_t span = (rows - 1) * uint64_t(stride) + row;
		const auto* ref = av_frame_get_plane_buffer(frame, int(p));
		if (!ref || !ref->data || span > PTRDIFF_MAX)
			return false;
		const uintptr_t start = reinterpret_cast<uintptr_t>(ref->data);
		const uintptr_t at = reinterpret_cast<uintptr_t>(frame->data[p]);
		if (at < start || at - start > ref->size || span > ref->size - (at - start)
			|| span > UINTPTR_MAX - at || (at % bytes) || (uint64_t(stride) % bytes))
			return false;
		starts[p]=at;
		ends[p]=at+uintptr_t(span);
		for (unsigned q=0;q<p;++q)
			if (starts[p]<ends[q] && starts[q]<ends[p])
				return false;
	}
	return true;
}

// Existing Media Kit conversion expects CPU planes. Convert only a genuine
// hardware AVFrame from a configured decoder. On any failure leave the
// input and its device reference intact. No hardware backend is selected here.
inline int
Run002EnsureCpuFrame(AVFrame* frame, AVPixelFormat expected = AV_PIX_FMT_NONE)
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
			|| (expected != AV_PIX_FMT_NONE && cpu->format != expected)
			|| cpu->hw_frames_ctx || cpu->width != frame->width
			|| cpu->height != frame->height || !Run002CpuPlanes(cpu))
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
