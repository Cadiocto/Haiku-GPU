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
    const bool pending=!strcmp(mode,"timeout");
    const bool foreign=!strcmp(mode,"foreign-binding");
    const bool resizeBefore=!strcmp(mode,"resize-before");
    const bool resizeAfter=!strcmp(mode,"resize-after");
    const bool format=!strcmp(mode,"format-after");
    const bool noDraw=!strcmp(mode,"draw-none");
    const bool heightOnly=!strcmp(mode,"height-only");
    const bool widthOnly=!strcmp(mode,"width-only");
    const bool readResize=!strcmp(mode,"read-resize");
    // Resolve these even against optional reference headers from before the
    // private dispatch table included the texture-storage/draw-route getters.
    auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(eglGetProcAddress("glGetIntegerv"));
    auto drawBuffer=reinterpret_cast<PFNGLDRAWBUFFERPROC>(eglGetProcAddress("glDrawBuffer"));
    assert(get && drawBuffer);
    auto replaceStorage=[&](int width,int height,int fmt) {
        glTexImage2D(GL_TEXTURE_2D,0,fmt,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        assert(glGetError()==GL_NO_ERROR);
    };
    GLint original=0;
    get(GL_TEXTURE_BINDING_2D,&original);
    assert(original>0);
    GLuint unrelated=0;
    auto checkBinding=[&] {
        GLint active=0,tex=0;
        get(GL_ACTIVE_TEXTURE,&active);
        get(GL_TEXTURE_BINDING_2D,&tex);
        assert(active==GL_TEXTURE3 && GLuint(tex)==unrelated && glGetError()==GL_NO_ERROR);
    };
    if (!strcmp(mode,"detach-before") || resizeBefore) {
        if (resizeBefore) replaceStorage(8,8,GL_RGBA8);
        else glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
        assert(glGetError()==GL_NO_ERROR);
        accepted=e.begin();
    } else {
        if (foreign) {
            glActiveTexture(GL_TEXTURE3);
            glGenTextures(1,&unrelated);
            glBindTexture(GL_TEXTURE_2D,unrelated);
            assert(unrelated && unrelated!=GLuint(original));
        }
        assert(e.begin());
        if (foreign) checkBinding();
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
        } else if (resizeAfter || format || widthOnly || heightOnly) {
            replaceStorage((resizeAfter || widthOnly)?8:16,(resizeAfter || heightOnly)?8:16,
                           format?GL_RGB8:GL_RGBA8);
            assert(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        } else if (noDraw) {
            drawBuffer(GL_NONE);
            GLint route=0;
            get(GL_DRAW_BUFFER0,&route);
            assert(route==GL_NONE && glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        } else assert(normal || pending || foreign || readResize);
        assert(glGetError()==GL_NO_ERROR);
        accepted=e.publish(ticket);
        if (foreign) {
            assert(accepted);
            checkBinding();
            glDeleteTextures(1,&unrelated);
            glActiveTexture(GL_TEXTURE0);
        }
    }
    int rc=0;
    if (normal || pending || foreign) {
        assert(accepted && e.state()==State::Ready && ticket.serial==1 && ticket.texture==GLuint(original));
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
        if (pending) {
            // Exactly one synthetic timeout at the caller's nonblocking wait;
            // never manufacture a successful signal or skip real retirement.
            auto saved=glClientWaitSync;
            glClientWaitSync=[](GLsync sync,GLbitfield flags,GLuint64 ns)->GLenum {
                assert(sync && flags==0 && ns==0);
                return GL_TIMEOUT_EXPIRED;
            };
            assert(!e.reclaim(ticket) && e.state()==State::Draining);
            assert(!e.begin() && !e.destroy());
            glClientWaitSync=saved;
        }
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        while (!e.reclaim(ticket)) {
            assert(e.state()==State::Draining && std::chrono::steady_clock::now()<until);
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
        assert(e.destroy());
        printf("EXCHANGE_TARGET mode=%s outcome=PASS GPU=NOT_RUN\n",mode);
    } else {
        if (readResize) {
            // External mutation after a valid producer publication (software
            // test only). Complete the writer before the consumer observes it.
            assert(accepted && e.state()==State::Ready && ticket.serial==1
                   && ticket.texture==GLuint(original));
            replaceStorage(8,8,GL_RGBA8);
            auto finishGL=reinterpret_cast<PFNGLFINISHPROC>(eglGetProcAddress("glFinish"));
            assert(finishGL);
            finishGL();
            assert(glGetError()==GL_NO_ERROR);
            use(r);
            accepted=e.read(ticket);
        }
        if (accepted) {
            printf("EXCHANGE_TARGET mode=%s outcome=STALE_ACCEPTED GPU=NOT_RUN\n",mode);
            rc=3;
        } else {
            assert(e.state()==State::Lost);
            if (!readResize) assert(ticket.texture==77 && ticket.serial==1234);
            printf("EXCHANGE_TARGET mode=%s outcome=REFUSED GPU=NOT_RUN\n",mode);
        }
    }
    use(EGL_NO_CONTEXT);
    assert(eglDestroyContext(d,r) && eglDestroyContext(d,w) && eglTerminate(d) && eglReleaseThread());
    return rc;
}
}
int main(int argc,char** argv) { return argc==2 ? n150_gl::exercise(argv[1]):2; }
