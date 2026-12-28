// SPDX-License-Identifier: MIT
// Optional bridge for CPU-decoded and linear NV12/P010 frames.
// Upload directly from mapped planes, never construct a temporary RGB bitmap.
#pragma once
#include "DesktopVideo.h"
namespace n150_gl {
class PlaneUpload {
public:
    PlaneUpload()=default;
    PlaneUpload(const PlaneUpload&)=delete;
    PlaneUpload& operator=(const PlaneUpload&)=delete;
    bool stage(const uint8_t* src,size_t bytes,const n150_media::LinearSurface& s,
               n150_media::SdrMatrix matrix,Planes& out)
    {
        out={};
        const auto ctx=eglGetCurrentContext();
        if (!ctx || (context && ctx!=context) || !src || bytes<s.bytes
            || !n150_media::validLinearSurface(s) || s.yPitch>INT32_MAX || s.uvPitch>INT32_MAX
            || (matrix!=n150_media::SdrMatrix::Limited601 && matrix!=n150_media::SdrMatrix::Limited709))
            return false;
        if (!context) { context=ctx; glGenTextures(2,ids); }
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glPixelStorei(GL_UNPACK_SWAP_BYTES,0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        const bool alloc=width!=s.width || height!=s.height || ten!=s.p010;
        glActiveTexture(GL_TEXTURE1);
        for (unsigned i=0;i<2;++i) {
            glBindTexture(GL_TEXTURE_2D,ids[i]);
            const GLsizei w=i ? (s.width+1)/2 : s.width;
            const GLsizei h=i ? (s.height+1)/2 : s.height;
            const GLint storage=i ? (s.p010?GL_RG16UI:GL_RG8UI) : (s.p010?GL_R16UI:GL_R8UI);
            const GLenum type=s.p010?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE;
            const GLenum fmt=i ? GL_RG_INTEGER : GL_RED_INTEGER;
            const void* p=src+(i ? s.uvOffset : s.yOffset);
            glPixelStorei(GL_UNPACK_ROW_LENGTH,(i?s.uvPitch/2:s.yPitch)/(s.p010?2:1));
            if (alloc) glTexImage2D(GL_TEXTURE_2D,0,storage,w,h,0,fmt,type,p);
            else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,fmt,type,p);
        }
        glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,4);
        glBindTexture(GL_TEXTURE_2D,0);
        glActiveTexture(GL_TEXTURE0);
        if (!ids[0] || !ids[1] || glGetError()!=GL_NO_ERROR) { close(); return false; }
        width=s.width; height=s.height; ten=s.p010;
        out={ids[0],ids[1],GLsizei(width),GLsizei(height),ten,matrix};
        return true;
    }
    bool close() {
        if (!context || eglGetCurrentContext()!=context) return false;
        glDeleteTextures(2,ids);
        ids[0]=ids[1]=0;
        width=height=0;
        context=EGL_NO_CONTEXT;
        return glGetError()==GL_NO_ERROR;
    }
private:
    EGLContext context=EGL_NO_CONTEXT;
    GLuint ids[2]{};
    unsigned width=0,height=0;
    bool ten=false;
};
}
