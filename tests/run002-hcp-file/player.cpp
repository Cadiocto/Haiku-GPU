// SPDX-License-Identifier: MIT
// Private worker through the pinned FFmpeg VAAPI dispatcher and real
// libva dlopen. The register model consumes a separate CPU reference.
#include "Run002StreamWorker.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstdlib>

void setupModel(unsigned,const char*);
void compareRow(unsigned,unsigned,const uint8_t*);
void closeModel(unsigned);
namespace {
struct Importer {
	unsigned bits,frames=0;
	int64_t last=-1;
	VASurfaceID old=VA_INVALID_SURFACE;
	bool offer(VADisplay d,const AVFrame& f,int64_t stamp)
	{
		assert(stamp>last && f.width>0 && f.height>0 && f.format==AV_PIX_FMT_VAAPI);
		const VASurfaceID id=uintptr_t(f.data[3]);
		if (old!=VA_INVALID_SURFACE && id!=old) {
			VAImageFormat fmt{};
			fmt.fourcc=bits==10 ? VA_FOURCC_P010:VA_FOURCC_NV12;
			VAImage img{};
			assert(!vaCreateImage(d,&fmt,f.width,f.height,&img));
			assert(vaGetImage(d,old,0,0,f.width,f.height,img.image_id)!=VA_STATUS_SUCCESS);
			assert(!vaDestroyImage(d,img.image_id));
		}
		old=id;
		auto* dst=av_frame_alloc();
		assert(dst);
		dst->format=bits==10 ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
		assert(av_hwframe_transfer_data(dst,&f,0)==0 && Run002CpuPlanes(dst));
		assert(dst->width==f.width && dst->height==f.height);
		for (unsigned p=0;p<2;++p) for (int y=0;y<(f.height>>p);++y)
			compareRow(p,y,dst->data[p]+dst->linesize[p]*y);
		av_frame_free(&dst);
		last=stamp;
		++frames;
		return true;
	}
	bool retired(const AVFrame& f) { return old==uintptr_t(f.data[3]); }
};
}
int main(int argc,char** argv)
{
	assert(argc==5);
	const unsigned bits=std::atoi(argv[2]),expected=std::atoi(argv[4]);
	assert(bits==8 || bits==10);
	setupModel(bits,argv[3]);
	AVFormatContext* format=nullptr;
	assert(avformat_open_input(&format,argv[1],nullptr,nullptr)==0 && format->nb_streams==1);
	auto* src=avcodec_alloc_context3(nullptr);
	auto* stream=format->streams[0];
	assert(src && avcodec_parameters_to_context(src,stream->codecpar)==0);
	src->pkt_timebase={1,1000000};
	Importer importer{bits};
	auto* p=av_packet_alloc();
	assert(p);
	{
		n150_stream::Decoder decoder;
		using Mode=n150_stream::Connection;
		n150_stream::Decoder wrong;
		assert(wrong.openSurfaces(*src,Mode::TrustedHighIp)==AVERROR(EINVAL));
		int rc=decoder.openSurfaces(*src,!strcmp(argv[3],"ordinary") ? Mode::General:Mode::TrustedHcpIp);
		while (!rc && av_read_frame(format,p)==0) {
			av_packet_rescale_ts(p,stream->time_base,src->pkt_timebase);
			rc=decoder.sendSurfacePacket(p);
			if (!rc) {
				rc=decoder.receiveSurface(importer);
				if (!rc) assert(decoder.retireSurface(importer));
			}
			av_packet_unref(p);
		}
		if (expected) {
			assert(!rc && importer.frames==expected && fgetc(stdin)==EOF);
			assert(decoder.sendSurfacePacket(nullptr)==0);
			assert(decoder.receiveSurface(importer)==AVERROR_EOF);
			assert(decoder.closeSurfaces());
		} else assert(rc<0 && !importer.frames);
	}
	av_packet_free(&p);
	avcodec_free_context(&src);
	avformat_close_input(&format);
	closeModel(importer.frames);
}
