// SPDX-License-Identifier: MIT
#pragma once
#include "DesktopVideo.h"
#include "../../../media/Run002VideoConvert.h"

namespace n150_gl {
// Context-bound upload for decoded, refcounted CPU AVFrames. The caller
// serializes stage/draw/close on a dedicated reader context, and holds a
// reference during stage. No PBO remains bound, so the frame may be released
// immediately afterwards. Planes are borrowed until the next stage or close.
class AvPlaneUpload {
public:
    AvPlaneUpload()=default;
    AvPlaneUpload(const AvPlaneUpload&)=delete;
    AvPlaneUpload& operator=(const AvPlaneUpload&)=delete;
    // A caller which cannot carry a picture rectangle must still
    // reject cropped input. Never silently show coded padding.
    bool stage(AVFrame* frame,Planes& output)
    {
        output={};
        if (!frame || frame->crop_left || frame->crop_right || frame->crop_top
            || frame->crop_bottom) return false;
        return upload(frame,output);
    }
    bool stage(AVFrame* frame,VideoView& output)
    {
        output.planes={};
        output.picture={};
        if (!frame || frame->width<=0 || frame->height<=0) return false;
        const size_t width=frame->width,height=frame->height;
        // AVFrame crop fields are size_t and can overflow in a sum.
        // Leave chroma at the original origin, including for odd crops.
        if (frame->crop_left>=width || frame->crop_right>=width-frame->crop_left
            || frame->crop_top>=height || frame->crop_bottom>=height-frame->crop_top
            || !upload(frame,output.planes)) return false;
        output.picture={int(frame->crop_left),int(frame->crop_top),
            int(width-frame->crop_left-frame->crop_right),
            int(height-frame->crop_top-frame->crop_bottom)};
        return true;
    }
private:
    bool upload(AVFrame* frame,Planes& output)
    {
        const auto ctx=eglGetCurrentContext();
        if (!ctx || (context && ctx!=context) || !frame || frame->hw_frames_ctx
            || frame->width<4 || frame->height<4 || frame->width>16384 || frame->height>16384
            || frame->width%4 || frame->height%4 || frame->decode_error_flags
            || frame->flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED)
            || frame->color_range!=AVCOL_RANGE_MPEG
            || (frame->chroma_location!=AVCHROMA_LOC_UNSPECIFIED
                && frame->chroma_location!=AVCHROMA_LOC_CENTER && frame->chroma_location!=AVCHROMA_LOC_LEFT)
            || !Run002CpuPlanes(frame)) return false;
        using n150_media::SdrMatrix;
        SdrMatrix matrix;
        if (frame->colorspace==AVCOL_SPC_BT709 && frame->color_trc==AVCOL_TRC_BT709
            && frame->color_primaries==AVCOL_PRI_BT709) matrix=SdrMatrix::Limited709;
        else if ((frame->colorspace==AVCOL_SPC_BT470BG || frame->colorspace==AVCOL_SPC_SMPTE170M)
            && (frame->color_trc==AVCOL_TRC_BT709 || frame->color_trc==AVCOL_TRC_SMPTE170M)
            && (frame->color_primaries==AVCOL_PRI_BT470BG || frame->color_primaries==AVCOL_PRI_SMPTE170M))
            matrix=SdrMatrix::Limited601;
        else return false;
        const bool planar=frame->format==AV_PIX_FMT_YUV420P || frame->format==AV_PIX_FMT_YUV420P10LE;
        const bool high=frame->format==AV_PIX_FMT_YUV420P10LE || frame->format==AV_PIX_FMT_P010LE;
        if (!planar && frame->format!=AV_PIX_FMT_NV12 && frame->format!=AV_PIX_FMT_P010LE) return false;
        if (!planar && frame->linesize[1]%(high?4:2)) return false;
        if (planar && high && !n150_media::detail::validPlanarTen(*frame)) return false;
        if (!context) { context=ctx; glGenTextures(3,ids); }
        const bool resize=w!=frame->width || h!=frame->height || format!=frame->format;
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glPixelStorei(GL_UNPACK_SWAP_BYTES,0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        glActiveTexture(GL_TEXTURE1);
        for (int i=0;i<(planar?3:2);++i) {
            const bool pair=i && !planar;
            const auto width=frame->width>>(i!=0),height=frame->height>>(i!=0);
            const auto kind=pair?GL_RG_INTEGER:GL_RED_INTEGER;
            const auto channels=pair?(high?GL_RG16UI:GL_RG8UI):(high?GL_R16UI:GL_R8UI);
            const auto type=high?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE;
            glBindTexture(GL_TEXTURE_2D,ids[i]);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,frame->linesize[i]/(high?2:1)/(pair?2:1));
            if (resize) glTexImage2D(GL_TEXTURE_2D,0,channels,width,height,0,kind,type,frame->data[i]);
            else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,kind,type,frame->data[i]);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT,4);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glBindTexture(GL_TEXTURE_2D,0);
        glActiveTexture(GL_TEXTURE0);
        if (!ids[0] || !ids[1] || !ids[2] || glGetError()!=GL_NO_ERROR) { close(); return false; }
        w=frame->width; h=frame->height; format=frame->format;
        output={ids[0],ids[1],w,h,high,matrix,planar?ids[2]:0};
        return true;
    }
public:
    bool close()
    {
        if (!context || eglGetCurrentContext()!=context) return false;
        glDeleteTextures(3,ids);
        for (auto& i:ids) i=0;
        context=EGL_NO_CONTEXT;
        w=h=0; format=-1;
        return glGetError()==GL_NO_ERROR;
    }
private:
    GLuint ids[3]{};
    EGLContext context=EGL_NO_CONTEXT;
    int w=0,h=0,format=-1;
};
}
