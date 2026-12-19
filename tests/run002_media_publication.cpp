// SPDX-License-Identifier: MIT
// Linux test of the exact native plugin bodies after applying RUN002 patches.
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <cassert>
using status_t = int;
using uint32 = uint32_t;
using addr_t = uintptr_t;
enum { B_OK, B_ERROR = -100, B_NO_MEMORY, B_BAD_DATA, B_LAST_BUFFER_ERROR, B_WOULD_BLOCK };
enum { B_RGB32 = 1, AV_FRAME_FLAG_INTERLACED = 1, AVERROR_EOF = -177 };
#define AVERROR(e) (-(e))
#define USE_SWS_FOR_COLOR_SPACE_CONVERSION 1

struct AVFrame { int width, height, flags; uint8_t* data[8]; int linesize[8]; };
static int sendResult, receiveResult, handled;
static int imageBytes = 192, rows = 3, swsCalls, allocations, frees;
static bool haveScaler = true;
static int filterResult = B_WOULD_BLOCK;
static uint8_t* scaleInput;
static int avcodec_send_packet(void*, void*) { return sendResult; }
static int avcodec_receive_frame(void*, AVFrame*) { return receiveResult; }
static int colorspace_to_pixfmt(int f) { assert(f == B_RGB32); return 0; }
static int av_image_get_buffer_size(int,int,int,int) { return imageBytes; }
static int av_image_alloc(uint8_t** out,int*,int,int,int,int)
{ out[0] = static_cast<uint8_t*>(std::malloc(192)); ++allocations; return 192; }
static void av_freep(uint8_t** p) { assert(*p); std::free(*p); *p = nullptr; ++frees; }
static int sws_scale(void*,uint8_t** p,int*,int,int,uint8_t**,int*)
{ ++swsCalls; scaleInput = p[0]; return rows; }

struct AVCodecDecoder {
	void* fCodecContext = nullptr;
	AVFrame *fRawDecodedPicture, *fPostProcessedDecodedPicture;
	size_t fDecodedDataSizeInBytes = 192;
	bool fConvertedToTarget = true;
	int fOutputColorSpace = B_RGB32;
	int fRun002InputPixelFormat = 0;
	struct { uint32 size_used = 192; struct { struct { uint32 bytes_per_row = 64; } raw_video; } u; } fHeader;
	void* fSwsContext = nullptr;
	uint8_t* fDecodedData = nullptr;
	uint8_t* fConvertTarget = nullptr;
	int threaded = B_ERROR;
	AVCodecDecoder(AVFrame& input, AVFrame& output)
		: fRawDecodedPicture(&input), fPostProcessedDecodedPicture(&output) {}
	~AVCodecDecoder() { std::free(fDecodedData); }
	status_t _FlushOneVideoFrameFromDecoderBuffer();
	status_t _DeinterlaceAndColorConvertVideoFrame();
	status_t _HandleNewVideoFrameAndUpdateSystemState() { ++handled; return B_OK; }
	status_t _ProcessFilterGraph(AVFrame*,const AVFrame*,int,int,int) { return filterResult; }
	void* _CreateSwsContext(int,int,int) { return haveScaler ? this : nullptr; }
	status_t _ScaleFrameThreaded(int,int) { return threaded; }
};

#include "decoder-methods.inc"

int main()
{
	AVFrame input{}, output{};
	uint8_t raw[192]{};
	alignas(64) uint8_t direct[192]{};
	input.width = 16;
	input.height = 3;
	input.data[0] = raw;
	AVCodecDecoder dec(input,output);
	dec.fConvertTarget = direct;
	receiveResult = AVERROR(EAGAIN);
	assert(dec._FlushOneVideoFrameFromDecoderBuffer() == B_ERROR && !handled);
	receiveResult = AVERROR_EOF;
	assert(dec._FlushOneVideoFrameFromDecoderBuffer() == B_LAST_BUFFER_ERROR && !handled);
	sendResult = AVERROR(ENOMEM);
	receiveResult = 0;
	assert(dec._FlushOneVideoFrameFromDecoderBuffer() == B_NO_MEMORY && !handled);
	sendResult = AVERROR_EOF;
	assert(dec._FlushOneVideoFrameFromDecoderBuffer() == B_OK && handled == 1);

	const auto reject = [&](status_t code) {
		assert(dec._DeinterlaceAndColorConvertVideoFrame() == code);
		assert(!dec.fDecodedDataSizeInBytes && !dec.fConvertedToTarget);
	};
	imageBytes = -1; reject(B_BAD_DATA);
	imageBytes = 192; haveScaler = false; reject(B_ERROR);
	haveScaler = true; rows = -1; reject(B_ERROR);
	rows = 2; reject(B_ERROR);
	rows = 3;
	assert(dec._DeinterlaceAndColorConvertVideoFrame() == B_OK);
	assert(dec.fDecodedDataSizeInBytes == 192 && dec.fConvertedToTarget);
	assert(output.data[0] == direct);
	int calls = swsCalls;
	dec.threaded = B_OK;
	assert(dec._DeinterlaceAndColorConvertVideoFrame() == B_OK && swsCalls == calls);
	dec.threaded = B_ERROR;
	input.flags = AV_FRAME_FLAG_INTERLACED;
	assert(dec._DeinterlaceAndColorConvertVideoFrame() == B_OK);
	assert(scaleInput == raw && allocations == 1 && frees == 1);
	filterResult = B_BAD_DATA; reject(B_BAD_DATA);
	assert(allocations == 2 && frees == 2);
	filterResult = B_OK; rows = 2; reject(B_ERROR);
	assert(allocations == 3 && frees == 3);
	puts("PASS: native Media Kit methods with mock FFmpeg: only a complete decoded/converted frame is published");
}
