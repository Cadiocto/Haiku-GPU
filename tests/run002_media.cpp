// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002CpuFrame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int allocs, unrefs;
static bool failTransfer, failCopy, wrongDimensions;
static uint8_t surface;
extern "C" AVFrame* av_frame_alloc() { ++allocs; return new AVFrame{}; }
extern "C" void av_frame_unref(AVFrame* f) { ++unrefs; memset(f, 0, sizeof(*f)); }
extern "C" void av_frame_move_ref(AVFrame* to, AVFrame* from) { *to = *from; *from = {}; }
extern "C" void av_frame_free(AVFrame** f) { delete *f; *f = nullptr; --allocs; }
extern "C" int av_frame_copy_props(AVFrame* to, const AVFrame* from)
{
	if (failCopy) return AVERROR(ENOMEM);
	to->pts = from->pts;
	to->best_effort_timestamp = from->best_effort_timestamp;
	return 0;
}
extern "C" int av_hwframe_transfer_data(AVFrame* to, const AVFrame* from, int flags)
{
	assert(from->hw_frames_ctx && flags == 0);
	if (failTransfer) return AVERROR(EIO);
	to->format = AV_PIX_FMT_NV12;
	to->width = from->width + wrongDimensions;
	to->height = from->height;
	to->data[0] = &surface;
	return 0;
}
extern "C" const AVPixFmtDescriptor* av_pix_fmt_desc_get(AVPixelFormat fmt)
{
	static const AVPixFmtDescriptor sw{0}, hw{AV_PIX_FMT_FLAG_HWACCEL};
	if (fmt == AV_PIX_FMT_NV12) return &sw;
	if (fmt == AV_PIX_FMT_VAAPI) return &hw;
	return nullptr;
}

int main()
{
	assert(Run002EnsureCpuFrame(nullptr) == AVERROR(EINVAL));
	AVFrame a{AV_PIX_FMT_NV12, 1920, 1080, nullptr, {&surface}, 37, 39};
	assert(Run002EnsureCpuFrame(&a) == 0 && allocs == 0 && unrefs == 0);
	a.format = AV_PIX_FMT_VAAPI;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(EINVAL));
	a.hw_frames_ctx = &surface;
	failTransfer = true;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(EIO) && unrefs == 0 && allocs == 0);
	failTransfer = false;
	wrongDimensions = true;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(EINVAL) && unrefs == 0 && allocs == 0);
	wrongDimensions = false;
	failCopy = true;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(ENOMEM) && unrefs == 0 && allocs == 0);
	failCopy = false;
	assert(Run002EnsureCpuFrame(&a) == 0 && allocs == 0 && unrefs == 1);
	assert(a.format == AV_PIX_FMT_NV12 && !a.hw_frames_ctx && a.data[0] == &surface
		&& a.pts == 37 && a.best_effort_timestamp == 39);
	puts("PASS: mock Media Kit hardware-frame download preserves timing and ownership");
}
