// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_WORKER_H
#define RENKU_RUN002_VA_WORKER_H

#include "Run002VaDecoder.h"

// Private C++ types, fixed linkage for the isolated component test. This is
// not an installed ABI. The owner serializes all calls, including callbacks.
namespace n150_media {
using WorkerPlayback=VaPlayback<3>;
using WorkerStorage=LinearStorage[3];
using WorkerClock=int64_t (*)(void*);
using WorkerSwap=bool (*)(void*,WorkerPlayback::Bitmap,int64_t);
using WorkerDetach=bool (*)(void*,WorkerPlayback::Bitmap);
}

extern "C" {
bool n150_va_attach(n150_media::VaDecoder*, AVCodecContext*, uint32_t);
VAStatus n150_va_release_probe(n150_media::VaDecoder*);
bool n150_va_configure(n150_media::WorkerPlayback*, const n150_media::WorkerStorage*,
	n150_media::SdrMatrix, const AVBufferRef*);
bool n150_va_frame(n150_media::VaDecoder*, n150_media::WorkerPlayback*, const AVFrame*);
n150_media::WorkerPlayback::Result n150_va_advance(n150_media::WorkerPlayback*);
bool n150_va_seek(n150_media::WorkerPlayback*);
bool n150_va_pause(n150_media::WorkerPlayback*, bool);
n150_media::WorkerPlayback::Event n150_va_present(n150_media::WorkerPlayback*,
	const n150_media::WorkerPlayback::Bitmap*, int64_t, int64_t*, void*,
	n150_media::WorkerClock, n150_media::WorkerSwap);
bool n150_va_close(n150_media::WorkerPlayback*, void*, n150_media::WorkerDetach);
}
#endif
