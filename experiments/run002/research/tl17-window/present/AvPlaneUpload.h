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
    bool stage(AVFrame* frame,VideoView& output,bool allowFullRange=false,bool private1080=false)
    {
        output.planes={};
        output.picture={};
        if (!frame || frame->width<=0 || frame->height<=0) return false;
        const size_t width=frame->width,height=frame->height;
        // AVFrame crop fields are size_t and can overflow in a sum.
        // Leave chroma at the original origin, including for odd crops.
        if (frame->crop_left>=width || frame->crop_right>=width-frame->crop_left
            || frame->crop_top>=height || frame->crop_bottom>=height-frame->crop_top
            || !upload(frame,output.planes,allowFullRange,private1080)) return false;
        output.picture={int(frame->crop_left),int(frame->crop_top),
            int(width-frame->crop_left-frame->crop_right),
            int(height-frame->crop_top-frame->crop_bottom)};
        return true;
    }
    // Interpret the same SDR metadata for EGL images and CPU-visible planes.
    // Existing converters default to limited range unless explicitly requested.
    static bool describe(const AVFrame& frame,n150_media::SdrMatrix& matrix,bool allowFullRange)
    {
        return n150_media::describeSdr(frame,matrix,allowFullRange);
    }
private:
    bool upload(AVFrame* frame,Planes& output,bool allowFullRange=false,bool private1080=false)
    {
        const auto ctx=eglGetCurrentContext();
        n150_media::SdrMatrix matrix;
        if (!ctx || (context && ctx!=context) || !frame || frame->hw_frames_ctx
            || frame->width<4 || frame->height<4 || frame->width>16384 || frame->height>16384
            || frame->decode_error_flags
            || frame->flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED)
            || !describe(*frame,matrix,allowFullRange) || !Run002CpuPlanes(frame)) return false;
        const bool planar=frame->format==AV_PIX_FMT_YUV420P || frame->format==AV_PIX_FMT_YUV420P10LE;
        const bool high=frame->format==AV_PIX_FMT_YUV420P10LE || frame->format==AV_PIX_FMT_P010LE;
        if (!planar && frame->format!=AV_PIX_FMT_NV12 && frame->format!=AV_PIX_FMT_P010LE) return false;
        if (!planar && frame->linesize[1]%(high?4:2)) return false;
        if (planar && high && !n150_media::detail::validPlanarTen(*frame)) return false;
        if (!context) { context=ctx; glGenTextures(3,ids); }
        // For the private 960x600 window, logical x=2*i+1 and y=2*j+1
        // select the second Y in each pair and every other luma row.
        // Leave the VA mapping untouched. Both GL textures are 960x540.
        const bool pairs=private1080 && !planar && frame->width==1920 && frame->height>=1080
            && !frame->crop_left && !frame->crop_top && !frame->crop_right
            && frame->crop_bottom==size_t(frame->height-1080);
        const bool resize=w!=frame->width || h!=frame->height || format!=frame->format
            || pairs!=paired;
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glPixelStorei(GL_UNPACK_SWAP_BYTES,0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        glActiveTexture(GL_TEXTURE1);
        for (int i=0;i<(planar?3:2);++i) {
            const bool pair=pairs || (i && !planar);
            // Keep the final chroma pair for odd coded dimensions.
            const auto width=i || pairs ? (frame->width+1)/2:frame->width;
            const auto height=pairs ? 540:i ? (frame->height+1)/2:frame->height;
            const auto kind=pair?GL_RG_INTEGER:GL_RED_INTEGER;
            const auto channels=pair?(high?GL_RG16UI:GL_RG8UI):(high?GL_R16UI:GL_R8UI);
            const auto type=high?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE;
            glBindTexture(GL_TEXTURE_2D,ids[i]);
            // For Y the RG texel is twice as wide as a sample. Its GL
            // row length therefore spans two source strides without
            // multiplying a potentially large signed AVFrame linesize.
            const auto pitch=frame->linesize[i];
            const auto* start=frame->data[i]+(pairs && !i ? pitch:0);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,pitch/(high?2:1)/(i && !planar?2:1));
            if (resize) glTexImage2D(GL_TEXTURE_2D,0,channels,width,height,0,kind,type,start);
            else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,kind,type,start);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT,4);
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glBindTexture(GL_TEXTURE_2D,0);
        glActiveTexture(GL_TEXTURE0);
        if (!ids[0] || !ids[1] || !ids[2] || glGetError()!=GL_NO_ERROR) { close(); return false; }
        w=frame->width; h=frame->height; format=frame->format; paired=pairs;
        output={ids[0],ids[1],w,h,high,matrix,planar?ids[2]:0,frame->color_range==AVCOL_RANGE_JPEG,pairs};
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
    bool paired=false;
};
}
