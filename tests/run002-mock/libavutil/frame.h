// SPDX-License-Identifier: MIT
#ifndef RUN002_TEST_AVFRAME
#define RUN002_TEST_AVFRAME
#include <stdint.h>
enum AVPixelFormat { AV_PIX_FMT_NONE = -1, AV_PIX_FMT_NV12, AV_PIX_FMT_VAAPI };
struct AVFrame {
	int format, width, height;
	void* hw_frames_ctx;
	uint8_t* data[8];
	int64_t pts, best_effort_timestamp;
};
AVFrame* av_frame_alloc();
void av_frame_unref(AVFrame*);
void av_frame_move_ref(AVFrame*, AVFrame*);
void av_frame_free(AVFrame**);
int av_frame_copy_props(AVFrame*, const AVFrame*);
#endif
