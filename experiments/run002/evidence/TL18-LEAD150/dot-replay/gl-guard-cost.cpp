// Software EGL only. Isolate CPU cost of drawTarget() state inspection.
#include "IrisClientApi.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <time.h>
#define private public
#include "RcsGlExchange.h"
#undef private
namespace n150_gl {
static uint64_t ns(clockid_t id) { timespec v{}; assert(clock_gettime(id,&v)==0); return uint64_t(v.tv_sec)*1000000000+v.tv_nsec; }
int measure(const char* mode) {
    assert(loadEgl());
    const auto d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    EGLint major=0,minor=0,count=0;
    assert(d && eglInitialize(d,&major,&minor) && eglBindAPI(EGL_OPENGL_API));
    const EGLint spec[]={EGL_SURFACE_TYPE,0,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    EGLConfig c{}; assert(eglChooseConfig(d,spec,&c,1,&count) && count==1);
    const auto w=eglCreateContext(d,c,EGL_NO_CONTEXT,attr),r=eglCreateContext(d,c,w,attr);
    assert(w && r);
    assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,w) && loadGl());
    const char* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    assert(renderer && (!strncmp(renderer,"llvmpipe",8) || !strncmp(renderer,"softpipe",8)));
    Exchange e; assert(e.create(r,16,16));
    GLuint unrelated=0;
    if (!strcmp(mode,"foreign")) {
        glActiveTexture(GL_TEXTURE3); glGenTextures(1,&unrelated); glBindTexture(GL_TEXTURE_2D,unrelated); assert(unrelated);
    } else assert(!strcmp(mode,"same"));
    for (unsigned i=0;i<1000;++i) assert(e.drawTarget());
    constexpr unsigned loops=100000;
    const auto wall=ns(CLOCK_MONOTONIC),cpu=ns(CLOCK_PROCESS_CPUTIME_ID);
    for (unsigned i=0;i<loops;++i) assert(e.drawTarget());
    const auto cpuEnd=ns(CLOCK_PROCESS_CPUTIME_ID),wallEnd=ns(CLOCK_MONOTONIC);
    if (unrelated) {
        GLint active=0,bind=0; glGetIntegerv(GL_ACTIVE_TEXTURE,&active); glGetIntegerv(GL_TEXTURE_BINDING_2D,&bind);
        assert(active==GL_TEXTURE3 && GLuint(bind)==unrelated && glGetError()==GL_NO_ERROR);
        glDeleteTextures(1,&unrelated);
    }
    assert(e.destroy());
    assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
    assert(eglDestroyContext(d,r) && eglDestroyContext(d,w) && eglTerminate(d) && eglReleaseThread());
    printf("mode=%s loops=%u wall_ns_per_call=%.1f cpu_ns_per_call=%.1f GPU=NOT_RUN\n",mode,loops,double(wallEnd-wall)/loops,double(cpuEnd-cpu)/loops);
    return 0;
}
}
int main(int argc,char** argv) { return argc==2 ? n150_gl::measure(argv[1]):2; }
