// SPDX-License-Identifier: MIT
// The function is extracted from the staged native plugin. The no-SDK
// path models only its metadata inputs; optional libavformat path opens a
// real generated VFR film. Neither executes a target plugin or GPU.
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#ifdef READER_FF7
extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/version.h>
}
static_assert(LIBAVFORMAT_VERSION_MAJOR==61 && LIBAVUTIL_VERSION_MAJOR==59);
#else
constexpr int64_t AV_NOPTS_VALUE=INT64_MIN;
constexpr int AV_TIME_BASE=1000000;
enum AVMediaType { AVMEDIA_TYPE_VIDEO, AVMEDIA_TYPE_AUDIO };
struct AVRational { int num, den; };
struct AVCodecParameters {
    AVMediaType codec_type;
    int frame_size;
    uint8_t* extradata;
    int extradata_size;
};
struct AVStream {
    AVCodecParameters* codecpar;
    int64_t nb_frames, duration;
    AVRational time_base;
};
struct AVFormatContext { int64_t duration; };
#endif
using int64=int64_t;
using bigtime_t=int64_t;
using status_t=int;
constexpr status_t B_OK=0;
#define TRACE(...) ((void)0)
struct BAutolock { explicit BAutolock(const int*) {} };
struct media_format { int marker; };
struct AVFormatReader {
    struct Stream {
        AVStream* fStream;
        AVFormatContext* fContext;
        double rate;
        bigtime_t duration;
        int fLock=0;
        media_format fFormat{123};
        double FrameRate() const { return rate; }
        bigtime_t Duration() const { return duration; }
        status_t GetStreamInfo(int64*,bigtime_t*,media_format*,const void**,size_t*) const;
    };
};
#include "reader-count.inc"

static int64_t read(AVStream& s,AVFormatContext& c,double rate,bigtime_t duration)
{
    AVFormatReader::Stream reader{&s,&c,rate,duration};
    int64 count=-1, span=-1;
    media_format format{0};
    const void* info=nullptr;
    size_t bytes=0;
    assert(reader.GetStreamInfo(&count,&span,&format,&info,&bytes)==B_OK);
    assert(span==duration && format.marker==123 && info==s.codecpar->extradata
        && bytes==size_t(s.codecpar->extradata_size));
    return count;
}
int main(int argc,char** argv)
{
    AVCodecParameters p{};
    AVStream s{};
    AVFormatContext c{};
    uint8_t extra[]={1,2,3};
    p.codec_type=AVMEDIA_TYPE_VIDEO;
    p.extradata=extra; p.extradata_size=sizeof(extra);
    s.codecpar=&p;
    s.nb_frames=8; s.duration=5632; s.time_base={1,15360};
    c.duration=366667;
    // Real VFR metadata from the optional fixture, nominal rate=30.
    // The old method substituted an eleven-frame estimate for eight.
    assert(read(s,c,30,366667)==(OLD ? 11:8));
    s.nb_frames=1; s.duration=AV_NOPTS_VALUE; c.duration=AV_NOPTS_VALUE;
    assert(read(s,c,1,0)==(OLD ? 0:1));
    s.nb_frames=25; s.duration=25; s.time_base={1,25};
    assert(read(s,c,25,1000000)==25);
    // Keep duration fallbacks when the container supplies no count.
    s.nb_frames=0; s.duration=48; s.time_base={1,24};
    assert(read(s,c,24,2000000)==48);
    s.duration=AV_NOPTS_VALUE; c.duration=2000000;
    assert(read(s,c,24,2000000)==48);
    c.duration=AV_NOPTS_VALUE;
    assert(read(s,c,24,0)==0);
    p.codec_type=AVMEDIA_TYPE_AUDIO; p.frame_size=1024; s.nb_frames=11;
    assert(read(s,c,48000,0)==11264);
    s.nb_frames=0; s.duration=48000; s.time_base={1,48000};
    assert(read(s,c,48000,1000000)==48000);
    printf("HOST_READER_COUNT mode=%s cases=8 PASS GPU=NOT_RUN\n",OLD ? "original":"corrected");
#ifdef READER_FF7
    if (argc==2) {
        AVFormatContext* actual=nullptr;
        assert(avformat_open_input(&actual,argv[1],nullptr,nullptr)==0);
        assert(avformat_find_stream_info(actual,nullptr)>=0 && actual->nb_streams==1);
        AVStream* video=actual->streams[0];
        assert(video->codecpar->codec_type==AVMEDIA_TYPE_VIDEO && video->codecpar->frame_size==0);
        assert(video->nb_frames==8);
        const auto rate=av_guess_frame_rate(nullptr,video,nullptr);
        assert(rate.num==30 && rate.den==1);
        const auto count=read(*video,*actual,av_q2d(rate),actual->duration);
        assert(count==(OLD ? 11:8));
        printf("HOST_READER_REAL_VFR nb_frames=%ld frame_size=%d guessed=%d/%d returned=%ld GPU=NOT_RUN\n",
            long(video->nb_frames),video->codecpar->frame_size,rate.num,rate.den,long(count));
        avformat_close_input(&actual);
    }
#else
    (void)argc; (void)argv;
#endif
}
