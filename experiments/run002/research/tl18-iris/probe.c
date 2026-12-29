/* SPDX-License-Identifier: MIT
 * Diagnostic reference, Linux software shim only. GLSL and dispatch sequence
 * from OI gpu-n150/run012/tl10/first/first.c. No GPU verdict. */
#ifdef NDEBUG
#error Assertions required
#endif
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl31.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    int sw=getenv("VERIFY_SW")!=NULL;
    int desktop=getenv("N150_CORE")!=NULL;
    int pbuffer=desktop && !getenv("N150_COMPUTE_ONLY");
    unsigned seed=getenv("N150_SECOND_CONTEXT")?0x10000u:0;
    assert((desktop && !pbuffer) || !seed);
    EGLDisplay d = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,NULL,NULL);
    EGLint major,minor,n;
    assert(d && eglInitialize(d,&major,&minor) && eglBindAPI(desktop?EGL_OPENGL_API:EGL_OPENGL_ES_API));
    const EGLint request[] = {EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE};
    const EGLint version[] = {EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,1,EGL_NONE};
    const EGLint request_gl[] = {EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,
        EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    const EGLint version_gl[] = {EGL_CONTEXT_MAJOR_VERSION,4,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    const EGLint size[] = {EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE};
    EGLConfig cfg;
    assert(eglChooseConfig(d,desktop?request_gl:request,&cfg,1,&n) && n==1);
    EGLSurface surface=pbuffer?eglCreatePbufferSurface(d,cfg,size):EGL_NO_SURFACE;
    assert(!pbuffer || surface);
    fprintf(stderr,"XCASE desktop=%d pbuffer=%d seed=%u\n",desktop,pbuffer,seed);
    EGLContext ctx = eglCreateContext(d,cfg,NULL,desktop?version_gl:version);
    assert(ctx && eglMakeCurrent(d,surface,surface,ctx));
    const char *renderer = (const char*)glGetString(GL_RENDERER);
    const char *(*driver)(EGLDisplay)=(const char *(*)(EGLDisplay))eglGetProcAddress("eglGetDisplayDriverName");
    fprintf(stderr,"XGL %s | %s | %s\n",renderer, glGetString(GL_VERSION),driver?driver(d):"-");
    assert(sw ? strstr(renderer,"llvmpipe")!=NULL : (driver && !strcmp(driver(d),"iris")));
    const char *src[] = {
        desktop?"#version 430 core\n":"#version 310 es\n",
        "layout(local_size_x=1) in;\n"
        "layout(std430,binding=0) buffer Sample { uint data[1024]; };\n"
        "void main(){data[511] ^= 0x9e3779b9u;}\n"};
    GLuint shader=glCreateShader(GL_COMPUTE_SHADER), prog=glCreateProgram(), b;
    const char *core="#version 430 core\n"
        "layout(local_size_x=1) in;"
        "layout(std430,binding=0) buffer Sample { uint data[1024]; };"
        "void main(){data[511] ^= 0x9e3779b9u;}";
    if(desktop) glShaderSource(shader,1,&core,NULL);
    else glShaderSource(shader,2,src,NULL);
    glCompileShader(shader);
    GLint ok=0;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    assert(ok);
    glAttachShader(prog,shader);
    glLinkProgram(prog);
    glGetProgramiv(prog,GL_LINK_STATUS,&ok);
    assert(ok);
    GLuint words[3072];
    for(unsigned i=0;i<3072;i++) words[i]=i+seed;
    glGenBuffers(1,&b);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER,b);
    glBufferData(GL_SHADER_STORAGE_BUFFER,sizeof words,words,GL_DYNAMIC_READ);
    glBindBufferRange(GL_SHADER_STORAGE_BUFFER,0,b,4096,4096);
    glUseProgram(prog);
    assert(glGetError()==GL_NO_ERROR);
    glDispatchCompute(1,1,1);
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    GLsync fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
    glFlush();
    assert(fence && glGetError()==GL_NO_ERROR);
    if(!sw){fprintf(stderr,"XSTOP metadata-only\n");fflush(stderr);_exit(0);}
    GLenum r=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,5000000000ull);
    assert(r==GL_ALREADY_SIGNALED||r==GL_CONDITION_SATISFIED);
    const GLuint *a=glMapBufferRange(GL_SHADER_STORAGE_BUFFER,0,sizeof words,GL_MAP_READ_BIT);
    assert(a);
    for(unsigned j=0;j<3072;j++) assert(a[j]==(words[j]^(j==1535?0x9e3779b9u:0)));
    fprintf(stderr,"XOR 1535 %#x -> %#x, 3071 other words unchanged. CPU PASS\n",words[1535],a[1535]);
    assert(glUnmapBuffer(GL_SHADER_STORAGE_BUFFER)&&!glGetError());
}
