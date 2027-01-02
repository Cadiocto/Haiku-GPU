// SPDX-License-Identifier: MIT
// Exercise the real desktop/window compositor with software EGL only.
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "DesktopVideo.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

namespace n150_gl {
static int exercise(bool fault)
{
    assert(loadEgl());
    const auto d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    assert(d && eglInitialize(d,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API));
    const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLConfig c{};
    EGLint count=0;
    assert(eglChooseConfig(d,spec,&c,1,&count) && count==1);
    const auto writer=eglCreateContext(d,c,EGL_NO_CONTEXT,attr);
    const auto reader=eglCreateContext(d,c,writer,attr);
    const EGLint out[]={EGL_WIDTH,windowWidth,EGL_HEIGHT,windowHeight,EGL_NONE};
    const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
    const auto output=eglCreatePbufferSurface(d,c,out);
    const auto scratch=eglCreatePbufferSurface(d,c,tiny);
    assert(writer && reader && output && scratch);
    auto use=[&](EGLContext ctx,EGLSurface s){assert(eglMakeCurrent(d,s,s,ctx));};
    use(reader,output);
    assert(loadGl());
    const char* driver=nullptr;
    const char* renderer=nullptr;
    assert(currentAdapter(driver,renderer)==Adapter::Software && renderer && !strncmp(renderer,"llvmpipe",8));
    DesktopVideo gl;
    assert(gl.init(3,Adapter::Software,true));
    const auto drawBuffer=reinterpret_cast<PFNGLDRAWBUFFERPROC>(eglGetProcAddress("glDrawBuffer"));
    assert(drawBuffer);
    GLint route=GL_NONE;
    EGLint render=EGL_NONE;
    glGetIntegerv(GL_DRAW_BUFFER0,&route);
    assert(eglQuerySurface(d,output,EGL_RENDER_BUFFER,&render) && render==EGL_BACK_BUFFER
        && (route==GL_BACK || route==GL_BACK_LEFT));
    std::vector<uint8_t> pixels(size_t(windowWidth)*windowHeight*4);
    auto pixelCheck=[&](unsigned r,unsigned g,unsigned b) {
        glReadPixels(0,0,windowWidth,windowHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        assert(glGetError()==GL_NO_ERROR);
        for (size_t i=0;i<pixels.size();i+=4) {
            assert(pixels[i]==r && pixels[i+1]==g && pixels[i+2]==b && pixels[i+3]==255);
        }
    };
    use(writer,scratch);
    Exchange desk;
    assert(desk.create(reader,1920,1200));
    unsigned refused=0,old=0,checked=0;
    for (unsigned frame=1;frame<=16;++frame) {
        assert(desk.begin());
        glDisable(GL_DITHER);
        glClearColor(frame/255.f,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        Ticket t{};
        assert(desk.publish(t) && t.serial==frame);
        use(reader,output);
        drawBuffer(GLenum(route));
        glDisable(GL_DITHER);
        glClearColor(0,0,1,1);
        glClear(GL_COLOR_BUFFER_BIT);
        if (fault) {
            // Valid default FBO state: old draw returned true but changed no
            // pixels. This is not a GPU execution receipt or a device test.
            drawBuffer(GL_NONE);
            assert(glGetError()==GL_NO_ERROR);
            const bool accepted=gl.draw(desk,t,3,0,nullptr,true);
            if (accepted) {
                assert(desk.state()==State::Draining);
                pixelCheck(0,0,255);
                ++old;
            } else {
                assert(desk.state()==State::Ready);
                pixelCheck(0,0,255);
                ++refused;
                drawBuffer(GLenum(route));
                assert(gl.draw(desk,t,3,0,nullptr,true));
                pixelCheck(frame,0,0);
                ++checked;
            }
        } else {
            assert(gl.draw(desk,t,3,0,nullptr,true));
            pixelCheck(frame,0,0);
            ++checked;
        }
        use(writer,scratch);
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (!desk.reclaim(t)) {
            assert(desk.state()==State::Draining && std::chrono::steady_clock::now()<until);
            std::this_thread::yield();
        }
    }
    assert(desk.destroy());
    use(reader,output);
    drawBuffer(GLenum(route));
    assert(gl.close());
    use(EGL_NO_CONTEXT,EGL_NO_SURFACE);
    assert(eglDestroyContext(d,reader) && eglDestroyContext(d,writer)
        && eglDestroySurface(d,output) && eglDestroySurface(d,scratch)
        && eglTerminate(d) && eglReleaseThread());
    printf("DEFAULT_DRAW_ROUTE fault=%u checked=%u refused=%u stale_accepted=%u GPU=NOT_RUN\n",
        unsigned(fault),checked,refused,old);
    return old?3:0;
}
}
int main(int argc,char** argv)
{
    if (argc!=2 || (strcmp(argv[1],"normal") && strcmp(argv[1],"none"))) return 2;
    return n150_gl::exercise(!strcmp(argv[1],"none"));
}
