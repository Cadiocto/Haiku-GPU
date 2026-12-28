// SPDX-License-Identifier: MIT
// Test-only, consumes isolated CPU-decoded clips on the EGL reader context.
#pragma once
#include "AvPlaneUpload.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

template<class Draw>
static unsigned decodeDesktopClip(const char* path,Draw draw)
{
    AVFormatContext* fmt=nullptr;
    require(avformat_open_input(&fmt,path,nullptr,nullptr)>=0
        && avformat_find_stream_info(fmt,nullptr)>=0 && fmt->nb_streams==1,"clip");
    auto* p=fmt->streams[0]->codecpar;
    const auto* codec=avcodec_find_decoder(p->codec_id);
    AVCodecContext* decoder=avcodec_alloc_context3(codec);
    require(codec && decoder && avcodec_parameters_to_context(decoder,p)>=0,"codec");
    decoder->thread_count=1;
    require(avcodec_open2(decoder,codec,nullptr)>=0,"open decoder");
    auto* frame=av_frame_alloc();
    auto* packet=av_packet_alloc();
    unsigned frames=0;
    int64_t last=AV_NOPTS_VALUE;
    require(frame && packet,"objects");
    for (;;) {
        int rc=av_read_frame(fmt,packet);
        const bool drain=rc==AVERROR_EOF;
        require(drain || rc>=0,"packet");
        require(avcodec_send_packet(decoder,drain?nullptr:packet)==0,"send");
        av_packet_unref(packet);
        while ((rc=avcodec_receive_frame(decoder,frame))==0) {
            require(frame->pts!=AV_NOPTS_VALUE && (last==AV_NOPTS_VALUE || frame->pts>last),"PTS");
            last=frame->pts;
            draw(frame,frames++);
            require(!frame->data[0],"input reference released");
        }
        require(rc==(drain?AVERROR_EOF:AVERROR(EAGAIN)),"drain");
        if (drain) break;
    }
    printf("AVFRAME decoder=%s frames=%u\n",codec->name,frames);
    av_packet_free(&packet);
    av_frame_free(&frame);
    avcodec_free_context(&decoder);
    avformat_close_input(&fmt);
    return frames;
}
