// SPDX-License-Identifier: MIT
// Execute the patched Media Kit conversion and publication methods with
// libavutil-backed frames. The original scaler and media services are probes.
#include "Run002VideoConvert.h"
#include "run002_yuv_reference.h"
extern "C" {
#ifdef RUN002_HOST_DECODE
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#endif
#include <libavutil/imgutils.h>
#include <libavutil/mem.h>
}
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <vector>

using status_t=int;
using uint32=uint32_t;
using int64=int64_t;
using addr_t=uintptr_t;
enum { B_OK, B_ERROR=-100, B_NO_MEMORY, B_BAD_DATA, B_WOULD_BLOCK };
enum { B_RGB32=1 };
#define USE_SWS_FOR_COLOR_SPACE_CONVERSION 1

struct media_header {
	uint32 size_used;
	struct { struct { uint32 bytes_per_row; } raw_video; } u;
};
struct media_decode_info {};
static int calls,threaded,missing;
static AVPixelFormat colorspace_to_pixfmt(int) { return AV_PIX_FMT_RGB32; }
static int sws_scale(void*,uint8_t**,int*,int,int rows,uint8_t**,int*)
{
	++calls;
	return rows-missing;
}

struct AVCodecDecoder {
	AVFrame *fRawDecodedPicture,*fPostProcessedDecodedPicture=av_frame_alloc();
	size_t fDecodedDataSizeInBytes=0;
	bool fConvertedToTarget=false;
	int fOutputColorSpace=B_RGB32;
	AVPixelFormat fRun002InputPixelFormat;
	media_header fHeader{};
	void* fSwsContext=nullptr;
	uint8_t* fDecodedData=nullptr;
	uint8_t* fConvertTarget=nullptr;
	int pulls=0;
	explicit AVCodecDecoder(AVFrame* input)
		: fRawDecodedPicture(input),fRun002InputPixelFormat(AVPixelFormat(input->format))
	{
		fHeader.u.raw_video.bytes_per_row=4*input->width;
		fHeader.size_used=fHeader.u.raw_video.bytes_per_row*input->height;
	}
	~AVCodecDecoder()
	{
		free(fDecodedData);
		av_frame_free(&fPostProcessedDecodedPicture);
	}
	status_t _DeinterlaceAndColorConvertVideoFrame();
	status_t _DecodeVideo(void*,int64*,media_header*,media_decode_info* info __attribute__((unused)));
	status_t _DecodeNextVideoFrame() { ++pulls; return _DeinterlaceAndColorConvertVideoFrame(); }
	status_t _ProcessFilterGraph(AVFrame*,const AVFrame*,int,int,int) { return B_WOULD_BLOCK; }
	void* _CreateSwsContext(int,int,int) { return this; }
	status_t _ScaleFrameThreaded(int,int) { ++threaded; return B_ERROR; }
};

// Retain the Linux runner's unused-result diagnostic on every host.
static bool refuseScratch;
[[nodiscard]] static int scratchAllocation(void** ptr,size_t alignment,size_t bytes)
{
	if (refuseScratch) return ENOMEM;
	return posix_memalign(ptr,alignment,bytes);
}
#define posix_memalign scratchAllocation
#include "conversion.inc"
#undef posix_memalign

static AVFrame* makeFrame(const uint8_t* planar,int w,int h,bool ten,bool split,bool hd)
{
	AVFrame* f=av_frame_alloc();
	f->width=w;
	f->height=h;
	f->format=split ? (ten ? AV_PIX_FMT_YUV420P10LE : AV_PIX_FMT_YUV420P)
		: (ten ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12);
	f->color_primaries=hd ? AVCOL_PRI_BT709 : AVCOL_PRI_SMPTE170M;
	f->color_trc=hd ? AVCOL_TRC_BT709 : AVCOL_TRC_SMPTE170M;
	f->colorspace=hd ? AVCOL_SPC_BT709 : AVCOL_SPC_SMPTE170M;
	f->color_range=AVCOL_RANGE_MPEG;
	f->chroma_location=AVCHROMA_LOC_LEFT;
	// Separate buffers, distinct strides and no padding after the last row.
	for (int p=0;p<(split ? 3 : 2);++p) {
		const int row=(ten ? 2 : 1)*(p ? (w+1)/2*(split ? 1:2) : w);
		const int rows=p ? (h+1)/2 : h;
		f->linesize[p]=row+2*(p+1);
		f->buf[p]=av_buffer_alloc((rows-1)*f->linesize[p]+row);
		assert(f->buf[p]);
		f->data[p]=f->buf[p]->data;
	}
	for (int p=0;p<3;++p) {
		const int index=split || !p ? p : 1;
		for (int y=0;y<(p ? (h+1)/2 : h);++y) {
			auto* row=f->data[index]+y*f->linesize[index];
			for (int x=0;x<(p ? (w+1)/2 : w);++x) {
				const int at=(split || !p ? x : x*2+p-1)*(ten ? 2 : 1);
				if (!ten) row[at]=*planar++;
				else {
					int word=planar[0]+256*planar[1];
					planar+=2;
					if (!split) word<<=6;
					row[at]=uint8_t(word);
					row[at+1]=uint8_t(word>>8);
				}
			}
		}
	}
	return f;
}

static void checkOutput(AVFrame* f,const uint8_t* planar,bool ten,bool hd)
{
	const int w=f->width,h=f->height;
	AVCodecDecoder d(f);
	const size_t n=w*h*4;
	const int before=calls+threaded;
	uint8_t* buffer=nullptr;
	assert(!posix_memalign(reinterpret_cast<void**>(&buffer),64,n+128));
	memset(buffer,0x52,n+128);
	// The first negotiated frame is cached. Later calls take the original
	// direct path when both row and destination satisfy decoder alignment.
	assert(d._DeinterlaceAndColorConvertVideoFrame()==B_OK && !d.fConvertedToTarget);
	for (int i=0;i<3;++i) {
		auto* dst=buffer+64+(i==2);
		int64 count=0;
		media_header header{};
		assert(d._DecodeVideo(dst,&count,&header,nullptr)==B_OK && count==1);
		assert(header.size_used==n && d.pulls==i && !d.fDecodedDataSizeInBytes);
		assert(d.fConvertedToTarget==(i==1 && w%16==0));
		assert(!d.fConvertTarget && before==calls+threaded);
		checkBgra(planar,ten,hd,w,h,dst,4*w,0,f->color_range==AVCOL_RANGE_JPEG);
		assert(buffer[63]==0x52 && dst[n]==0x52);
	}
	free(buffer);
}

static void convert(const uint8_t* planar,int w,int h,bool ten,bool split,bool hd)
{
	AVFrame* f=makeFrame(planar,w,h,ten,split,hd);
	checkOutput(f,planar,ten,hd);
	av_frame_free(&f);
}

#ifdef RUN002_HOST_DECODE
// The full host FFmpeg has software decoders for all seven streams. The
// minimal private VA build has no software AV1 backend. Test it separately.
static void decode(const char* clip,bool ten)
{
	AVFormatContext* format=nullptr;
	assert(avformat_open_input(&format,clip,nullptr,nullptr)==0);
	assert(avformat_find_stream_info(format,nullptr)>=0 && format->nb_streams==1);
	const auto* params=format->streams[0]->codecpar;
	const auto* codec=avcodec_find_decoder(params->codec_id);
	assert(codec);
	auto* context=avcodec_alloc_context3(codec);
	assert(context && avcodec_parameters_to_context(context,params)==0);
	context->thread_count=1;
	assert(avcodec_open2(context,codec,nullptr)==0);
	auto* pkt=av_packet_alloc();
	auto* frame=av_frame_alloc();
	int count=0;
	const AVPixelFormat expected=ten ? AV_PIX_FMT_YUV420P10LE : AV_PIX_FMT_YUV420P;
	std::vector<uint8_t> data(av_image_get_buffer_size(expected,128,80,1));
	for (;;) {
		const int status=av_read_frame(format,pkt);
		assert(status==0 || status==AVERROR_EOF);
		assert(avcodec_send_packet(context,status ? nullptr : pkt)==0);
		av_packet_unref(pkt);
		int result;
		while ((result=avcodec_receive_frame(context,frame))==0) {
			assert(frame->width==128 && frame->height==80 && frame->format==expected);
			assert(!frame->hw_frames_ctx && Run002EnsureCpuFrame(frame)==0);
			assert(av_image_copy_to_buffer(data.data(),int(data.size()),frame->data,
				frame->linesize,expected,128,80,1)==int(data.size()));
			checkOutput(frame,data.data(),ten,true);
			++count;
			av_frame_unref(frame);
		}
		assert(result==(status ? AVERROR_EOF : AVERROR(EAGAIN)));
		if (status) break;
	}
	assert(count==16 && !threaded && !calls);
	printf("PASS direct CPU AVFrames decoder=%s depth=%u frames=16 RGB32=48 scaler=0\n",
		codec->name,ten ? 10 : 8);
	av_frame_free(&frame);
	av_packet_free(&pkt);
	avcodec_free_context(&context);
	avformat_close_input(&format);
}
#endif

// The reference sees contiguous samples before the layout conversion.
// Probe all remainder widths, heights, both matrices, full and limited
// ranges, and the final chroma pair on planes with no trailing padding.
static void colorCases()
{
	unsigned frames=0;
	uint64_t pixels=0;
	const auto test=[&](int w,int h,bool ten,bool split,bool hd,bool full) {
		const int count=w*h+2*((w+1)/2)*((h+1)/2);
		std::vector<uint8_t> data(count*(ten ? 2:1));
		uint32_t seed=uint32_t(count);
		for (int i=0;i<count;++i) {
			seed=seed*1664525u+1013904223u;
			const unsigned sample=seed>>22;
			data[i*(ten?2:1)]=uint8_t(sample);
			if (ten) data[2*i+1]=sample>>8;
		}
		auto* f=makeFrame(data.data(),w,h,ten,split,hd);
		if (full) f->color_range=AVCOL_RANGE_JPEG;
		if (full && split && !ten && (w&1)) f->format=AV_PIX_FMT_YUVJ420P;
		if ((w+h)&1) {
			f->color_primaries=AVCOL_PRI_UNSPECIFIED;
			f->color_trc=AVCOL_TRC_UNSPECIFIED;
		}
		if (ten && !split) {
			for (int p=0;p<2;++p) for (int y=0;y<(p ? (h+1)/2:h);++y)
				for (int x=0;x<(p ? 2*((w+1)/2):w);++x)
					f->data[p][y*f->linesize[p]+2*x]|=63;
		}
		checkOutput(f,data.data(),ten,hd);
		++frames;
		pixels+=w*h;
		av_frame_free(&f);
	};
	for (bool ten:{false,true}) for (bool split:{false,true})
		for (bool hd:{false,true}) for (bool full:{false,true}) {
			for (int w=1;w<=8;++w) for (int h=1;h<=8;++h)
				test(w,h,ten,split,hd,full);
			test(854,480,ten,split,hd,full);
			test(960,542,ten,split,hd,full);
			test(131,79,ten,split,hd,full);
		}
	printf("PASS SDR601/709 full/limited odd tails frames=%u RGB32=%u pixels=%llu scaler=0\n",
		frames,3*frames,(unsigned long long)3*pixels);
}

static void controls()
{
	constexpr int w=16,h=8;
	uint8_t data[w*h*3]{};
	AVFrame* f=makeFrame(data,w,h,true,true,true);
	AVCodecDecoder d(f);
	const auto trial=[&](status_t result,bool scaler) {
		int before=calls;
		assert(d._DeinterlaceAndColorConvertVideoFrame()==result);
		assert((d.fDecodedDataSizeInBytes!=0)==(result==B_OK));
		assert(calls==before+int(scaler) && !d.fConvertedToTarget);
	};
	refuseScratch=true;
	trial(B_NO_MEMORY,false);
	assert(!d.fDecodedData && !d.fPostProcessedDecodedPicture->data[0]);
	refuseScratch=false;
	trial(B_OK,false);
	assert(d.fDecodedData && !(reinterpret_cast<uintptr_t>(d.fDecodedData)&63));
	puts("PASS aligned scratch allocation refusal, no publication and successful retry");
	const AVFrame original=*f;
	auto fallback=[&] { trial(B_OK,true); *f=original; };
	auto reject=[&] { trial(B_BAD_DATA,false); *f=original; };
	f->color_range=AVCOL_RANGE_UNSPECIFIED; fallback();
	f->colorspace=AVCOL_SPC_UNSPECIFIED; fallback();
	f->color_primaries=AVCOL_PRI_BT2020; fallback();
	f->color_trc=AVCOL_TRC_SMPTE2084; fallback();
	f->chroma_location=AVCHROMA_LOC_TOP; fallback();
	f->crop_top=1; fallback();
	f->flags=AV_FRAME_FLAG_INTERLACED; fallback();
	f->data[0]+=(h-1)*f->linesize[0]; f->linesize[0]*=-1; fallback();
	f->format=AV_PIX_FMT_YUVJ420P; fallback();
	d.fOutputColorSpace=2; fallback(); d.fOutputColorSpace=B_RGB32;
	missing=1; f->colorspace=AVCOL_SPC_UNSPECIFIED; trial(B_ERROR,true); *f=original; missing=0;
	f->flags=AV_FRAME_FLAG_CORRUPT; reject();
	f->decode_error_flags=1; reject();
	f->linesize[0]=1; reject();
	f->data[1]=f->data[0]; reject();
	f->data[1]=nullptr; reject();
	f->data[2]+=2; reject();
	d.fHeader.u.raw_video.bytes_per_row--; reject(); d.fHeader.u.raw_video.bytes_per_row++;
	d.fHeader.size_used--; reject(); d.fHeader.size_used++;
	assert(n150_media::convertVideoBgra(f,f->data[0],w*h*4,w*4)==n150_media::Conversion::Invalid);
	memset(d.fDecodedData,0xc3,d.fHeader.size_used);
	// Corrupt the final V value. Detect it before writing even a single pixel.
	f->data[2][f->buf[2]->size-1]=4;
	reject();
	for (unsigned i=0;i<d.fHeader.size_used;++i) assert(d.fDecodedData[i]==0xc3);
	av_frame_free(&f);
	// Odd geometry has one more sample on both chroma axes. Reject a
	// malformed tail before converting even the first complete block.
	f=makeFrame(data,9,7,true,true,true);
	f->color_range=AVCOL_RANGE_JPEG;
	f->data[2][f->buf[2]->size-1]=4;
	assert(n150_media::convertVideoBgra(f,d.fDecodedData,9*7*4,9*4)
		==n150_media::Conversion::Invalid);
	for (unsigned i=0;i<d.fHeader.size_used;++i) assert(d.fDecodedData[i]==0xc3);
	av_frame_free(&f);
	for (bool ten:{false,true}) for (bool split:{false,true}) {
		uint8_t small[12*8*3]{};
		for (size_t i=0;i<sizeof(small);++i) small[i]=uint8_t((i*37)&(ten && (i&1) ? 3 : 255));
		convert(small,12,8,ten,split,false);
	}
	puts("PASS decoder SDR601 planar/semiplanar, fallback, partial scaler, alias, truncation and publication");
}

int main(int argc,char** argv)
{
	if (argc==1) { controls(); colorCases(); return 0; }
#ifdef RUN002_HOST_DECODE
	if (argc==4 && !strcmp(argv[1],"--direct")) { decode(argv[2],atoi(argv[3])==10); return 0; }
#endif
	assert(argc==3);
	const bool ten=atoi(argv[2])==10;
	constexpr int w=128,h=80;
	std::vector<uint8_t> data(w*h*3/(ten ? 1 : 2));
	for (int i=0;i<16;++i) {
		assert(fread(data.data(),1,data.size(),stdin)==data.size());
		for (bool split:{true,false}) convert(data.data(),w,h,ten,split,true);
	}
	assert(getchar()==EOF && !ferror(stdin) && !calls && !threaded);
	printf("PASS AVCodecDecoder CPU %s %s decoded=16 layouts=2 RGB32=96 scaler=0 GPU=UNTESTED\n",
		argv[1],argv[2]);
}
