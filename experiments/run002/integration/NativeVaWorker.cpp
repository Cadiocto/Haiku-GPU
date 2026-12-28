// SPDX-License-Identifier: MIT
// The player imports only the synchronous raw-bitmap entry point.
// VA decoder entry points below still require a separately qualified VCS owner.
#include "../media/Run002VaWorker.h"

using namespace n150_media;

extern "C" int n150_va_stage_bitmap_v1(void* dest, size_t bytes, const void* src,
	size_t used, int shared)
{
	return Run002CpuBitmapStage(dest,bytes,src,used,shared);
}

extern "C" bool n150_va_attach(VaDecoder* gate, AVCodecContext* codec, uint32_t mask)
{
	return gate && codec && gate->attach(*codec,mask);
}

extern "C" bool n150_va_frame(VaDecoder* gate, VaPlayback<3>* playback, const AVFrame* frame)
{
	return gate && playback && frame && gate->submit(*playback,*frame);
}

extern "C" VAStatus n150_va_release_probe(VaDecoder* gate)
{
	return gate ? gate->releaseProbe() : VA_STATUS_ERROR_INVALID_PARAMETER;
}

extern "C" bool n150_va_configure(WorkerPlayback* playback, const WorkerStorage* slots,
	SdrMatrix matrix, const AVBufferRef* pool)
{
	return playback && slots && playback->configure(*slots,matrix,pool);
}

extern "C" WorkerPlayback::Result n150_va_advance(WorkerPlayback* playback)
{
	return playback ? playback->advance() : WorkerPlayback::Result::Invalid;
}

extern "C" bool n150_va_seek(WorkerPlayback* playback)
{
	if (!playback) return false;
	playback->seek();
	return true;
}

extern "C" bool n150_va_pause(WorkerPlayback* playback, bool paused)
{
	if (!playback) return false;
	playback->pause(paused);
	return true;
}

extern "C" WorkerPlayback::Event n150_va_present(WorkerPlayback* playback,
	const WorkerPlayback::Bitmap* back, int64_t maxLate, int64_t* wait,
	void* cookie, WorkerClock clock, WorkerSwap swap)
{
	if (wait) *wait=0;
	if (!playback || !back || !clock || !wait || !swap || maxLate<=0)
		return WorkerPlayback::Event::Invalid;
	return playback->present(*back,[&] { return clock(cookie); },maxLate,false,*wait,
		[&](WorkerPlayback::Bitmap bitmap,int64_t pts) { return swap(cookie,bitmap,pts); });
}

extern "C" bool n150_va_close(WorkerPlayback* playback, void* cookie, WorkerDetach detach)
{
	return playback && detach && playback->close(
		[&](WorkerPlayback::Bitmap bitmap) { return detach(cookie,bitmap); });
}

#include "../media/Run002StreamWorker.h"
