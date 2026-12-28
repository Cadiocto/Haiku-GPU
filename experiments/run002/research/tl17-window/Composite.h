// SPDX-License-Identifier: MIT
// GL 3.3 reference for packed SDR video and quarter-turn presentation.
// OpenGL may use software Mesa. No native submission evidence is generated.
#pragma once
#define GL_GLEXT_PROTOTYPES 1
#include <GL/glcorearb.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace tl17 {
inline void require(bool ok,const char* why)
{
    if (!ok) {
        fprintf(stderr,"%s EGL=%#x GL=%#x\n",why,eglGetError(),glGetError());
        abort();
    }
}
#include "WindowTest.h"

constexpr const char* fullVertex=R"(#version 330 core
void main() {
    vec2 k=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(k*2.-1.,0.,1.);
})";
constexpr const char* videoFragment=R"(#version 330 core
uniform usampler2D luma;
uniform usampler2D chroma;
uniform int shift;
out vec4 outPixel;
void main() {
    ivec2 at=ivec2(gl_FragCoord.xy);
    int scale=(shift==6)?4:1;
    int y=int(texelFetch(luma,at,0).r>>shift)-16*scale;
    ivec2 uv=ivec2(texelFetch(chroma,at/2,0).rg>>uint(shift))-128*scale;
    ivec3 rgb=ivec3(117489*uv.y,-13975*uv.x-34925*uv.y,138438*uv.x)+76309*y;
    rgb=clamp((max(rgb,ivec3(0))+32768*scale)/(65536*scale),0,255);
    outPixel=vec4(vec3(rgb)/255.,1.);
})";
constexpr const char* triangleVertex=R"(#version 330 core
uniform int variant;
void main() {
    const vec2 p[4]=vec2[4](vec2(-.75,-.75),vec2(.75,-.75),vec2(.75,.75),vec2(-.75,.75));
    gl_Position=vec4(p[(variant+gl_VertexID)%4],.5,1.);
})";
constexpr const char* triangleFragment=R"(#version 330 core
out vec4 outPixel;
void main(){outPixel=vec4(1.,.25,0.,1.);})";
constexpr const char* rotateFragment=R"(#version 330 core
uniform sampler2D frame;
uniform int angle;
out vec4 outPixel;
void main() {
    ivec2 d=ivec2(gl_FragCoord.xy);
    int row=1919-d.y;
    ivec2 at=angle==90?ivec2(row,1199-d.x):ivec2(1919-row,d.x);
    outPixel=texelFetch(frame,at,0);
})";

inline GLuint linkShaders(const char* vertex,const char* fragment)
{
    GLuint p=glCreateProgram();
    for (GLenum type:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}) {
        const auto shader=glCreateShader(type);
        const char* src=type==GL_VERTEX_SHADER?vertex:fragment;
        glShaderSource(shader,1,&src,nullptr);
        glCompileShader(shader);
        int ok=0;
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if (!ok) {
            char info[2048]{};
            glGetShaderInfoLog(shader,sizeof info,nullptr,info);
            fprintf(stderr,"%s\n",info);
            abort();
        }
        glAttachShader(p,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(p);
    int ok=0;
    glGetProgramiv(p,GL_LINK_STATUS,&ok);
    require(ok,"link");
    return p;
}

struct Composite {
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLSurface target=EGL_NO_SURFACE;
    EGLContext owner=EGL_NO_CONTEXT;
    GLuint video=0,triangle=0,rotate=0,vao=0,tex[3]{};
    unsigned swaps=0,decoded=0;
    bool useX=false;
    std::vector<uint32_t> actual;
    explicit Composite(bool hosted):useX(hosted),actual(1200*1920)
    {
        if (useX) {
            x11=XOpenDisplay(nullptr);
            require(x11,"display");
            const auto screen=XDefaultScreen(x11);
            require(XDefaultDepth(x11,screen)==24,"24 bit display");
            visual=XVisualIDFromVisual(XDefaultVisual(x11,screen));
            window=XCreateSimpleWindow(x11,XDefaultRootWindow(x11),0,0,1200,1920,0,0,0);
            require(window && XMapRaised(x11,window),"window");
            XSync(x11,0);
            display=eglGetDisplay(x11);
        } else display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
        require(eglInitialize(display,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API),"EGL");
        const EGLint attr[]={EGL_SURFACE_TYPE,useX ? EGL_WINDOW_BIT:EGL_PBUFFER_BIT,
            EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,
            EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
        EGLConfig config=nullptr,all[256]{};
        EGLint count=0;
        require(eglChooseConfig(display,attr,all,256,&count),"config");
        for (int i=0;i<count && !config;++i) {
            int id=0;
            require(eglGetConfigAttrib(display,all[i],EGL_NATIVE_VISUAL_ID,&id),"visual");
            if (!useX || static_cast<unsigned long>(id)==visual) config=all[i];
        }
        const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
            EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
        require(config,"matching config");
        owner=eglCreateContext(display,config,EGL_NO_CONTEXT,profile);
        const EGLint size[]={EGL_WIDTH,1200,EGL_HEIGHT,1920,EGL_NONE};
        target=useX ? eglCreateWindowSurface(display,config,window,nullptr):
            eglCreatePbufferSurface(display,config,size);
        require(owner && target && eglMakeCurrent(display,target,target,owner),"current");
        const char* name=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        require(name && !strncmp(name,"llvmpipe (",10),"expect llvmpipe");
        printf("COMPOSITE renderer=%s version=%s\n",name,glGetString(GL_VERSION));
        glDisable(GL_DITHER);
        glDisable(GL_MULTISAMPLE);
        glGenVertexArrays(1,&vao);
        glBindVertexArray(vao);
        glGenTextures(3,tex);
        video=linkShaders(fullVertex,videoFragment);
        triangle=linkShaders(triangleVertex,triangleFragment);
        rotate=linkShaders(fullVertex,rotateFragment);
    }
    void bind(unsigned plane)
    {
        glActiveTexture(GL_TEXTURE0+plane);
        glBindTexture(GL_TEXTURE_2D,tex[plane]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    }
    void convert(const uint8_t* src,unsigned step,uint32_t* rgb)
    {
        assert(step==1 || step==2);
        bind(0);
        const GLenum type=step==1 ? GL_UNSIGNED_BYTE:GL_UNSIGNED_SHORT;
        glTexImage2D(GL_TEXTURE_2D,0,step==1 ? GL_R8UI:GL_R16UI,128,80,0,GL_RED_INTEGER,type,src);
        bind(1);
        glTexImage2D(GL_TEXTURE_2D,0,step==1 ? GL_RG8UI:GL_RG16UI,64,40,0,GL_RG_INTEGER,type,src+128*80*step);
        glViewport(0,0,128,80);
        glUseProgram(video);
        glUniform1i(glGetUniformLocation(video,"luma"),0);
        glUniform1i(glGetUniformLocation(video,"chroma"),1);
        glUniform1i(glGetUniformLocation(video,"shift"),step==1?0:6);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,128,80,GL_BGRA,GL_UNSIGNED_BYTE,rgb);
        require(!glGetError(),"two-plane BT.709");
        ++decoded;
    }
    void overlay(unsigned variant,uint32_t* pixels)
    {
        glViewport(0,0,32,32);
        glUseProgram(triangle);
        glUniform1i(glGetUniformLocation(triangle,"variant"),variant);
        glEnable(GL_SCISSOR_TEST);
        glScissor(0,0,32,32);
        glClearColor(83/255.f,123/255.f,173/255.f,25/255.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES,0,3);
        glDisable(GL_SCISSOR_TEST);
        glReadPixels(0,0,32,32,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
        require(!glGetError(),"triangle");
    }
    void present(const uint32_t* image,const uint32_t* ref,int angle)
    {
        assert(angle==90 || angle==270);
        bind(2);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1920,1200,0,GL_BGRA,GL_UNSIGNED_BYTE,image);
        glUseProgram(rotate);
        glUniform1i(glGetUniformLocation(rotate,"frame"),2);
        glUniform1i(glGetUniformLocation(rotate,"angle"),angle);
        glViewport(0,0,1200,1920);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1200,1920,GL_BGRA,GL_UNSIGNED_BYTE,actual.data());
        require(!glGetError(),"rotate");
        for (int i=0;i<1920;++i)
            require(!memcmp(actual.data()+1200*(1919-i),ref+i*1200,4800),"full rotated frame");
        require(eglSwapBuffers(display,target) && eglWaitClient(),"swap");
        if (useX) {
            XSync(x11,0);
            auto* raster=XGetImage(x11,window,0,0,1200,1920,0xffffffUL,2);
            require(raster,"XGetImage");
            for (int i=0;i<1920;++i) for (int j=0;j<1200;++j)
                require(XGetPixel(raster,j,i)==(ref[i*1200+j]&0xffffff),"post-swap X11 RGB");
            XDestroyImage(raster);
        }
        ++swaps;
    }
    void close()
    {
        assert(decoded==112 && swaps==224);
        glDeleteTextures(3,tex);
        glDeleteVertexArrays(1,&vao);
        glUseProgram(0);
        for (auto program:{video,triangle,rotate}) glDeleteProgram(program);
        require(!glGetError() && eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
            && eglDestroyContext(display,owner) && eglDestroySurface(display,target)
            && eglTerminate(display) && eglReleaseThread(),"release");
        if (useX) {
            XDestroyWindow(x11,window);
            XCloseDisplay(x11);
        }
        printf("COMPOSITE PASS frames=%u swaps=%u X11=%d visible_rgb=%llu model_only=1\n",
            decoded,swaps,int(useX),useX ? 224ULL*1200*1920:0ULL);
    }
};
}
