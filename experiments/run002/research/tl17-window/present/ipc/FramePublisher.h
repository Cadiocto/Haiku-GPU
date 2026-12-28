// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../media/Run002PlaneProtocol.h"
#include <cstring>
#include "../../../../media/Run002VideoConvert.h"

namespace n150_ipc {
// Software decode -> semiplanar storage. No intermediate RGB.
// The caller supplies PTS in microseconds on the current stream timeline.
template<class Object>
bool pack(Object& object,AVFrame* frame,Tag tag)
{
    if (!frame || frame->hw_frames_ctx || frame->decode_error_flags
        || frame->flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED)
        || frame->width<=0 || frame->height<=0 || frame->width>4096 || frame->height>4096
        || frame->width%2 || frame->height%2 || frame->color_range!=AVCOL_RANGE_MPEG
        || frame->crop_top>=size_t(frame->height) || frame->crop_bottom>=size_t(frame->height)-frame->crop_top
        || frame->crop_left>=size_t(frame->width) || frame->crop_right>=size_t(frame->width)-frame->crop_left
        || (frame->chroma_location!=AVCHROMA_LOC_UNSPECIFIED && frame->chroma_location!=AVCHROMA_LOC_LEFT
            && frame->chroma_location!=AVCHROMA_LOC_CENTER) || !Run002CpuPlanes(frame)) return false;
    const auto transfer=frame->color_trc;
    const auto primaries=frame->color_primaries;
    const bool standard=transfer==AVCOL_TRC_BT709 || transfer==AVCOL_TRC_UNSPECIFIED;
    const bool unspecified=primaries==AVCOL_PRI_UNSPECIFIED;
    Frame f{};
    if (frame->colorspace==AVCOL_SPC_BT709 && standard && (unspecified || primaries==AVCOL_PRI_BT709))
        f.matrix=709;
    else if ((frame->colorspace==AVCOL_SPC_BT470BG || frame->colorspace==AVCOL_SPC_SMPTE170M)
        && (standard || transfer==AVCOL_TRC_SMPTE170M)
        && (unspecified || primaries==AVCOL_PRI_BT470BG || primaries==AVCOL_PRI_SMPTE170M))
        f.matrix=601;
    else return false;
    const bool planar=frame->format==AV_PIX_FMT_YUV420P || frame->format==AV_PIX_FMT_YUV420P10LE;
    const bool ten=frame->format==AV_PIX_FMT_P010LE || frame->format==AV_PIX_FMT_YUV420P10LE;
    if (!planar && frame->format!=AV_PIX_FMT_NV12 && frame->format!=AV_PIX_FMT_P010LE) return false;
    f.tag=tag;
    f.abi=version;
    f.format=ten ? p010 : nv12;
    f.width=frame->width;
    f.height=frame->height;
    f.left=frame->crop_left;
    f.right=frame->crop_right;
    f.top=frame->crop_top;
    f.bottom=frame->crop_bottom;
    const auto bytes=f.width*(ten?2:1);
    f.yPitch=(bytes+63u)&~63u;
    f.uvPitch=f.yPitch+64;
    f.bytes=sizeof(Frame)+f.height*f.yPitch+(f.height/2)*f.uvPitch;
    return object.make(f,[&](uint8_t* y,uint8_t* uv) {
        for (unsigned p=0;p<(planar?3u:2u);++p) {
            for (unsigned row=0;row<(p ? f.height/2 : f.height);++row) {
                auto* dst=p ? uv+row*f.uvPitch : y+row*f.yPitch;
                const auto* src=frame->data[p]+size_t(row)*frame->linesize[p];
                if (!planar || (!ten && !p)) { memcpy(dst,src,bytes); continue; }
                for (unsigned x=0;x<(p ? f.width/2 : f.width);++x) {
                    const unsigned at=p?2*x+p-1:x;
                    if (ten) {
                        const unsigned sample=src[2*x]+(unsigned(src[2*x+1])<<8);
                        if (sample>1023) return false;
                        dst[2*at]=uint8_t(sample<<6);
                        dst[2*at+1]=uint8_t(sample>>2);
                    } else dst[at]=src[x];
                }
            }
        }
        return true;
    });
}
}
