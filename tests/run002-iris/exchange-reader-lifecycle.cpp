// SPDX-License-Identifier: MIT
// Actual software EGL only. Exercise consumer binding and repeated leases.
#include "IrisClientApi.h"
#include "RcsGlExchange.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
namespace n150_gl {
static int exercise(const char* mode)
{
    assert(loadEgl());
    const auto d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    assert(d && eglInitialize(d,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API));
    const EGLint spec[]={EGL_SURFACE_TYPE,0,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,
        EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLConfig c{};
    EGLint count=0;
    assert(eglChooseConfig(d,spec,&c,1,&count) && count==1);
    const auto writer=eglCreateContext(d,c,EGL_NO_CONTEXT,attr);
    const auto reader=eglCreateContext(d,c,writer,attr);
    assert(writer && reader);
    auto use=[&](EGLContext ctx){assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx));};
    use(writer);
    assert(loadGl());
    const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    assert(renderer && (!strncmp(renderer,"llvmpipe",8) || !strncmp(renderer,"softpipe",8)));
    Exchange exchange;
    unsigned extent=16;
    assert(exchange.create(reader,extent,extent));
    use(reader);
    GLuint unrelated=0,readFbo=0;
    glGenTextures(1,&unrelated);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D,unrelated);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glGenFramebuffers(1,&readFbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
    assert(unrelated && readFbo && glGetError()==GL_NO_ERROR);
    const bool foreign=!strcmp(mode,"foreign-unit"),normal=!strcmp(mode,"normal");
    const bool positive=foreign || normal;
    int rc=0;
    unsigned checked=0;
    auto binding=[](GLenum property){GLint value=0; glGetIntegerv(property,&value); return value;};
    for (unsigned frame=1;frame<=(positive?16u:2u);++frame) {
        use(writer);
        if (frame==5 || frame==9) {
            assert(exchange.destroy());
            extent=(frame==5?24:16);
            assert(exchange.create(reader,extent,extent));
        }
        assert(exchange.begin());
        glClearColor(frame/255.f,0,0,1);
        glClear(GL_COLOR_BUFFER_BIT);
        Ticket ticket{};
        assert(exchange.publish(ticket) && ticket.serial==frame);
        use(reader);
        assert(!exchange.read({ticket.texture,ticket.serial-1}) && exchange.read(ticket));
        if (frame==2 && !positive) {
            // Deliberate consumer-side state interference. No GPU dispatch
            // or receipt fabrication; a rejected exchange remains lost.
            if (!strcmp(mode,"rebind")) glBindTexture(GL_TEXTURE_2D,unrelated);
            else if (!strcmp(mode,"unbind")) glBindTexture(GL_TEXTURE_2D,0);
            else if (!strcmp(mode,"resize"))
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            else if (!strcmp(mode,"format"))
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,extent,extent,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
            else assert(false);
            assert(glGetError()==GL_NO_ERROR);
            if (exchange.finish(ticket)) {
                assert(exchange.state()==State::Draining);
                rc=3;
            } else {
                assert(exchange.state()==State::Lost);
                use(writer);
                assert(!exchange.reclaim(ticket) && !exchange.begin() && !exchange.destroy());
            }
            break;
        }
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ticket.texture,0);
        assert(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        unsigned char pixel[4]{};
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        assert(pixel[0]==frame && pixel[1]==0 && pixel[2]==0 && pixel[3]==255);
        if (foreign) glActiveTexture(GL_TEXTURE3);
        assert(!exchange.finish({ticket.texture,ticket.serial-1}));
        assert(exchange.finish(ticket));
        if (foreign) {
            // The chosen unit and its independent binding must survive.
            const bool preserved=binding(GL_ACTIVE_TEXTURE)==GL_TEXTURE3
                && GLuint(binding(GL_TEXTURE_BINDING_2D))==unrelated;
            glActiveTexture(GL_TEXTURE0);
            if (!preserved || binding(GL_TEXTURE_BINDING_2D)!=0) {
                rc=3;
                break;
            }
        }
        ++checked;
        assert(glGetError()==GL_NO_ERROR);
        use(writer);
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        while (!exchange.reclaim(ticket)) {
            assert(exchange.state()==State::Draining && std::chrono::steady_clock::now()<until);
            std::this_thread::yield();
        }
    }
    if (positive && !rc) {
        assert(checked==16 && exchange.destroy());
        use(reader);
        glDeleteFramebuffers(1,&readFbo);
        glDeleteTextures(1,&unrelated);
        assert(glGetError()==GL_NO_ERROR);
    }
    use(EGL_NO_CONTEXT);
    assert(eglDestroyContext(d,reader) && eglDestroyContext(d,writer)
        && eglTerminate(d) && eglReleaseThread());
    printf("EXCHANGE_READER mode=%s outcome=%s checked=%u GPU=NOT_RUN\n",mode,
        rc?"OLD_DEFECT":positive?"PASS":"REFUSED",checked);
    return rc;
}
}
int main(int argc,char** argv) { return argc==2 ? n150_gl::exercise(argv[1]):2; }
