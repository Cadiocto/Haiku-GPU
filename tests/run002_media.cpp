// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002CpuFrame.h"
#include <assert.h>
#include <stdio.h>

static int allocs, unrefs;
static bool failTransfer, failCopy, wrongDimensions;
static unsigned defect;
static int format = AV_PIX_FMT_NV12;
static uint8_t surface;
alignas(16) static uint8_t plane[3][64], shared[192];
static AVBufferRef refs[3];
extern "C" AVFrame* av_frame_alloc() { ++allocs; return new AVFrame{}; }
extern "C" void av_frame_unref(AVFrame* f) { ++unrefs; *f = {}; }
extern "C" void av_frame_move_ref(AVFrame* to, AVFrame* from) { *to = *from; *from = {}; }
extern "C" void av_frame_free(AVFrame** f) { delete *f; *f = nullptr; --allocs; }
extern "C" AVBufferRef* av_frame_get_plane_buffer(AVFrame* f, int p) { return f->buf[p]; }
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
	to->format = format;
	to->width = from->width + wrongDimensions;
	to->height = from->height;
	for (unsigned p = 0; p < 3; p++) {
		refs[p] = {plane[p], sizeof(plane[p])};
		to->data[p] = plane[p];
		to->linesize[p] = 16;
		to->buf[p] = &refs[p];
	}
	if (defect == 1) to->data[1] = nullptr;
	if (defect == 2) to->linesize[1] = 5; // odd width needs six UV bytes
	if (defect == 3) refs[1].size = 21; // second UV row needs one more byte
	if (defect == 4) to->linesize[0] = -16;
	if (defect == 5) to->data[2] = nullptr;
	if (defect == 6) { // in-bounds alias: a UV interval must not cover luma rows
		to->data[1] = plane[0] + 8;
		to->buf[1] = &refs[0];
	}
	if (defect == 7) { // typical FFmpeg contiguous allocation, but disjoint planes
		refs[0] = {shared,sizeof(shared)};
		to->buf[1] = to->buf[2] = &refs[0];
		to->data[0] = shared;
		to->data[1] = shared+64;
		to->data[2] = shared+128;
	}
	if (defect == 8) { // address overflow even when reported allocation length is enough
		refs[0] = {reinterpret_cast<uint8_t*>(UINTPTR_MAX-15),64};
		to->data[0] = refs[0].data;
	}
	if (defect == 9) to->data[1] += 1; // unaligned 10-bit component
	if (defect == 10) to->linesize[0] = 15; // unaligned 10-bit rows
	return 0;
}
extern "C" const AVPixFmtDescriptor* av_pix_fmt_desc_get(AVPixelFormat fmt)
{
	static const AVPixFmtDescriptor sw{0}, hw{AV_PIX_FMT_FLAG_HWACCEL};
	if (fmt == AV_PIX_FMT_VAAPI) return &hw;
	return fmt >= AV_PIX_FMT_NV12 && fmt <= AV_PIX_FMT_RGB24 ? &sw : nullptr;
}
int main()
{
	assert(Run002EnsureCpuFrame(nullptr) == AVERROR(EINVAL));
	AVFrame a{AV_PIX_FMT_NV12, 5, 3, nullptr, {&surface}, 37, 39, {}, {}};
	assert(Run002EnsureCpuFrame(&a) == 0 && allocs == 0 && unrefs == 0);
	a.format = AV_PIX_FMT_VAAPI;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(EINVAL));
	a.hw_frames_ctx = &surface;
	const auto reject = [&a](int code) {
		assert(Run002EnsureCpuFrame(&a) == code && !allocs && !unrefs);
		assert(a.format == AV_PIX_FMT_VAAPI && a.hw_frames_ctx == &surface
			&& a.data[0] == &surface && a.pts == 37 && a.best_effort_timestamp == 39);
	};
	failTransfer = true; reject(AVERROR(EIO)); failTransfer = false;
	wrongDimensions = true; reject(AVERROR(EINVAL)); wrongDimensions = false;
	failCopy = true; reject(AVERROR(ENOMEM)); failCopy = false;
	for (defect = 1; defect <= 4; ++defect) reject(AVERROR(EINVAL));
	format = AV_PIX_FMT_YUV420P10LE; defect = 5; reject(AVERROR(EINVAL)); defect = 0;
	format = AV_PIX_FMT_NV12; defect=6; reject(AVERROR(EINVAL));
	defect=8; reject(AVERROR(EINVAL));
	format=AV_PIX_FMT_P010LE; defect=9; reject(AVERROR(EINVAL));
	defect=10; reject(AVERROR(EINVAL)); defect=0;
	format = AV_PIX_FMT_RGB24; reject(AVERROR(EINVAL));
	format = AV_PIX_FMT_P010LE;
	assert(Run002EnsureCpuFrame(&a, AV_PIX_FMT_NV12) == AVERROR(EINVAL));
	assert(a.hw_frames_ctx == &surface && a.pts == 37 && !unrefs);
	const int supported[] = {AV_PIX_FMT_NV12, AV_PIX_FMT_P010LE, AV_PIX_FMT_YUV420P10LE,
		AV_PIX_FMT_YUV420P, AV_PIX_FMT_YUVJ420P};
	for (int fmt : supported) {
		AVFrame b = a;
		format = fmt; unrefs = 0;
		assert(Run002EnsureCpuFrame(&b) == 0 && !allocs && unrefs == 1);
		assert(b.format == fmt && !b.hw_frames_ctx && b.data[1] == plane[1]
			&& b.pts == 37 && b.best_effort_timestamp == 39);
	}
	format=AV_PIX_FMT_P010LE; defect=7; unrefs=0;
	assert(Run002EnsureCpuFrame(&a)==0 && !allocs && unrefs==1
		&& a.data[0]==shared && a.data[1]==shared+64);
	puts("PASS: copyback copy/ownership, odd chroma, aligned 10-bit, no alias or pointer wrap");
}
