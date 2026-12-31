// SPDX-License-Identifier: MIT
#include "IrisClientApi.h"
#include "RcsGlExchange.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <chrono>
#include <thread>
namespace n150_gl {
static int exercise(const char* mode)
{
    assert(loadEgl());
    const auto d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    EGLint major=0,minor=0,count=0;
    assert(d && eglInitialize(d,&major,&minor) && eglBindAPI(EGL_OPENGL_API));
    const EGLint spec[]={EGL_SURFACE_TYPE,0,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,
        EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLConfig c{};
    assert(eglChooseConfig(d,spec,&c,1,&count) && count==1);
    const auto w=eglCreateContext(d,c,EGL_NO_CONTEXT,attr);
    const auto r=eglCreateContext(d,c,w,attr);
    assert(w && r);
    auto use=[&](EGLContext ctx){assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));};
    use(w);
    assert(loadGl());
    const char* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    assert(renderer && (!strncmp(renderer,"llvmpipe",8) || !strncmp(renderer,"softpipe",8)));
    Exchange e;
    assert(e.create(r,16,16));
    bool accepted=false;
    Ticket ticket{77,1234};
    const bool normal=!strcmp(mode,"normal");
    if (!strcmp(mode,"detach-before")) {
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
        assert(glGetError()==GL_NO_ERROR);
        accepted=e.begin();
    } else {
        assert(e.begin());
        glClearColor(1,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!strcmp(mode,"rebind")) glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        else if (!strcmp(mode,"detach-after"))
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
        else if (!strcmp(mode,"replace")) {
            GLuint replacement=0;
            glGenTextures(1,&replacement);
            glBindTexture(GL_TEXTURE_2D,replacement);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,replacement,0);
            assert(replacement && glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        } else assert(normal);
        assert(glGetError()==GL_NO_ERROR);
        accepted=e.publish(ticket);
    }
    int rc=0;
    if (normal) {
        assert(accepted && e.state()==State::Ready && ticket.serial==1);
        use(r);
        assert(e.read(ticket));
        GLuint fbo=0;
        glGenFramebuffers(1,&fbo);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ticket.texture,0);
        assert(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        unsigned char pixel[4]{};
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        assert(pixel[0]==255 && pixel[1]==0 && pixel[2]==0 && pixel[3]==255);
        assert(e.finish(ticket));
        glDeleteFramebuffers(1,&fbo);
        use(w);
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        while (!e.reclaim(ticket)) {
            assert(e.state()==State::Draining && std::chrono::steady_clock::now()<until);
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
        assert(e.destroy());
        printf("EXCHANGE_TARGET mode=%s outcome=PASS GPU=NOT_RUN\n",mode);
    } else if (accepted) {
        printf("EXCHANGE_TARGET mode=%s outcome=STALE_ACCEPTED GPU=NOT_RUN\n",mode);
        rc=3;
    } else {
        assert(e.state()==State::Lost && ticket.texture==77 && ticket.serial==1234);
        printf("EXCHANGE_TARGET mode=%s outcome=REFUSED GPU=NOT_RUN\n",mode);
    }
    use(EGL_NO_CONTEXT);
    assert(eglDestroyContext(d,r) && eglDestroyContext(d,w) && eglTerminate(d) && eglReleaseThread());
    return rc;
}
}
int main(int argc,char** argv) { return argc==2 ? n150_gl::exercise(argv[1]):2; }
