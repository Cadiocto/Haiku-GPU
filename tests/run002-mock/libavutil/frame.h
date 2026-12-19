// SPDX-License-Identifier: MIT
#ifndef RUN002_TEST_AVFRAME
#define RUN002_TEST_AVFRAME
#include <stdint.h>
#include <stddef.h>
struct AVBufferRef { uint8_t* data; size_t size; };
enum AVPixelFormat { AV_PIX_FMT_NONE = -1, AV_PIX_FMT_NV12, AV_PIX_FMT_VAAPI, AV_PIX_FMT_YUV420P, AV_PIX_FMT_YUVJ420P,
 AV_PIX_FMT_YUV420P10LE, AV_PIX_FMT_P010LE, AV_PIX_FMT_RGB24 };
struct AVFrame {
	int format, width, height;
	void* hw_frames_ctx;
	uint8_t* data[8];
	int64_t pts, best_effort_timestamp;
	int linesize[8];
	AVBufferRef* buf[8];
};
AVFrame* av_frame_alloc();
AVBufferRef* av_frame_get_plane_buffer(AVFrame*, int);
void av_frame_unref(AVFrame*);
void av_frame_move_ref(AVFrame*, AVFrame*);
void av_frame_free(AVFrame**);
int av_frame_copy_props(AVFrame*, const AVFrame*);
#endif
