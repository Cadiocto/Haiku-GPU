// SPDX-License-Identifier: MIT
// GL 3.3 desktop and SDR video. Dedicated reader context, top logical row at texture y=0.
// The display owner supplies the exact visible rectangles, excluding foreground windows.
// No swap or host pixel read in this class. Only the owner may present a successful draw.
#pragma once
#include "../../../rcs/RcsGlExchange.h"
#include "../../../media/Run002YuvDisplay.h"

namespace n150_gl {
// Fixed logical window output. The GPU handles the scale before readback.
constexpr int windowWidth=960,windowHeight=600;
struct Box { GLint x,y,w,h; };
struct Planes {
    GLuint y,uv;
    GLsizei width,height;
    bool ten;
    n150_media::SdrMatrix matrix;
    GLuint v=0; // Nonzero for three independent YUV420P or YUV420P10LE planes.
    // The existing SdrMatrix enum identifies coefficients; fullRange overrides
    // the default limited scale without changing the CPU converter's ABI.
    bool fullRange=false;
    // Private opaque 1080p window only. Two 960x540 RG integer textures.
    // width and height still identify the validated decoder allocation.
    bool pairs1080=false;
    uint64_t uploadBytes(uint64_t full) const {
        return pairs1080 ? uint64_t(960)*540*4*(ten?2:1):full;
    }
};
struct VideoView {
    Planes planes;
    Box target;
    Box visible[16];
    unsigned count;
    uint64_t generation;
    // Visible picture in luma texels, prior to scaling. All-zero means full storage.
    // Keep chroma in the same coordinate system as the original decoder surface.
    Box picture{};
    unsigned opacity=255; // Straight alpha in display-encoded RGB, per layer.
};
class DesktopVideo {
public:
    DesktopVideo()=default;
    DesktopVideo(const DesktopVideo&)=delete;
    DesktopVideo& operator=(const DesktopVideo&)=delete;

    // Use a fresh instance when the output or EGL context changes.
    bool init(uint64_t generation, Adapter required=Adapter::Iris, bool window=false,bool private1080=false)
    {
        const char *driver,*renderer;
        if (!generation || context || required==Adapter::Unknown
            || currentAdapter(driver,renderer)!=required) return false;
        context=eglGetCurrentContext();
        surface=eglGetCurrentSurface(EGL_DRAW);
        binding=generation;
        static constexpr auto vs=R"GL(#version 330 core
void main() {
    vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(p*2.-1.,0.,1.);
})GL";
        static constexpr auto fs=R"GL(#version 330 core
uniform sampler2D desk;
uniform usampler2D luma,chroma,third;
uniform ivec4 target,visible[16],picture;
uniform int count,angle,shift,hd,separateUV,scale10,fullRange,opacity;
out vec4 color;
void main() {
    ivec2 d=ivec2(gl_FragCoord.xy);
    // Convert physical coordinates to top-origin logical coordinates.
    // Readback mode maps GL row 0 directly to BBitmap row 0.
    ivec2 p=angle==0?2*d+ivec2(1):(angle==90?ivec2(1919-d.y,1199-d.x):ivec2(d.y,d.x));
    for(int i=0;i<count;++i) {
        ivec2 q=p-visible[i].xy;
        if(any(lessThan(q,ivec2(0))) || any(greaterThanEqual(q,visible[i].zw))) continue;
        // Exact 1:1 logical mapping (e.g. the 1080p window) needs
        // neither per-pixel division nor a second rounding operation.
        ivec2 offset=p-target.xy;
        ivec2 at=picture.xy+(picture.zw==target.zw?offset:
            (offset*2+1)*picture.zw/(2*target.zw));
        int k=scale10;
        int y=int(texelFetch(luma,at,0).r>>uint(shift));
        ivec2 uv=ivec2(texelFetch(chroma,at/2,0).rg>>uint(shift))-128*k;
        if (separateUV!=0) uv.y=int(texelFetch(third,at/2,0).r)-128*k;
        // BT.601/709, rounded fixed-point coefficients. Preserve the extra
        // P010 precision through the clamp, including full scale 0..1023.
        ivec4 c;
        int l;
        if(fullRange==0) {
            l=76309*(y-16*k);
            c=hd!=0?ivec4(117489,13975,34925,138438):ivec4(104597,25675,53279,132201);
        } else if(k==4) {
            l=65344*y;
            c=hd!=0?ivec4(102903,12240,30589,121252):ivec4(91612,22487,46664,115789);
        } else {
            l=65536*y;
            c=hd!=0?ivec4(103206,12276,30679,121609):ivec4(91881,22553,46802,116130);
        }
        ivec3 rgb=ivec3(c.x*uv.y,-c.y*uv.x-c.z*uv.y,c.w*uv.x);
        // k is exactly 1 (8-bit) or 4 (10-bit). The clamped numerator
        // is nonnegative, so a shift gives the same rounded integer.
        rgb=min((max(rgb+l,ivec3(0))+32768*k)>>(k==4?18:16),ivec3(255));
        if(opacity!=255) {
            ivec3 bg=ivec3(texelFetch(desk,p,0).rgb*255.+.5);
            rgb=(rgb*opacity+bg*(255-opacity)+127)/255;
        }
        color=vec4(vec3(rgb)/255.,1.);
        return;
    }
    color=vec4(texelFetch(desk,p,0).rgb,1.);
})GL";
        if (!surface || !(program=link(vs,fs))) return failInit();
        glUseProgram(program);
        glUniform1i(loc("desk"),0);
        glUniform1i(loc("luma"),1);
        glUniform1i(loc("chroma"),2);
        glUniform1i(loc("third"),3);
        // Keep the general renderer for occlusion, scaling and transparency,
        // including clean shader compile/link failure of this optional variant.
        if (window) {
            initWindow(vs,clip,false);
            if (private1080) initWindow(vs,compact,true);
        }
        glGenVertexArrays(1,&vao);
        glGenSamplers(1,&nearest);
        glSamplerParameteri(nearest,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glSamplerParameteri(nearest,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        if (!vao || !nearest || glGetError()!=GL_NO_ERROR) return failInit();
        return true;
    }

    bool supportsPairs() const { return compact.id!=0; }
    static bool pairGeometry(const Planes& f,const Box& picture) {
        return !f.v && f.width==1920 && f.height>=1080 && picture.x==0 && picture.y==0
            && picture.w==1920 && picture.h==1080;
    }

    // Video textures are owned and ordered on this context. For imported textures
    // the caller must insert the producer wait and retain them through consumption.
    bool draw(Exchange& source,Ticket ticket,uint64_t generation,int angle,const VideoView* video,
        bool windowCopy=false)
    {
        if (!context || eglGetCurrentContext()!=context || eglGetCurrentSurface(EGL_DRAW)!=surface
            || binding!=generation || (windowCopy ? angle!=0:(angle!=90 && angle!=270)) || !ticket.serial
            || source.state()!=State::Ready || glGetError()!=GL_NO_ERROR) return false;
        EGLint w=0,h=0;
        const auto display=eglGetCurrentDisplay();
        if (!eglQuerySurface(display,surface,EGL_WIDTH,&w) || !eglQuerySurface(display,surface,EGL_HEIGHT,&h)
            || w!=(windowCopy?windowWidth:1200) || h!=(windowCopy?windowHeight:1920)) return false;
        if (video && !valid(*video,generation)) return false;
        const bool pairs=video && video->planes.pairs1080;
        if (video) {
            const auto& f=video->planes;
            if (pairs && (!windowCopy || !supportsPairs() || !pairGeometry(f,video->picture)
                || !oneClip(*video) || video->target.x!=0 || video->target.y!=60)) return false;
            const auto single=f.ten?GL_R16UI:GL_R8UI;
            const auto pair=f.ten?GL_RG16UI:GL_RG8UI;
            if (f.y==ticket.texture || f.uv==ticket.texture
                || !plane(1,f.y,pairs?960:f.width,pairs?540:f.height,pairs?pair:single)
                || !plane(2,f.uv,(f.width+1)/2,pairs?540:(f.height+1)/2,f.v?single:pair)
                || (f.v && (f.v==ticket.texture || f.v==f.y || f.v==f.uv
                    || !plane(3,f.v,(f.width+1)/2,(f.height+1)/2,f.ten?GL_R16UI:GL_R8UI))))
                return false;
        }
        if (pairs) {
            useWindow(*video,compact);
        } else if (windowCopy && clip.id && video && oneClip(*video)) {
            useWindow(*video,clip);
        } else {
            glUseProgram(program);
            glUniform1i(loc("angle"),angle);
            glUniform1i(loc("count"),video ? GLint(video->count) : 0);
            if (video) general(*video);
        }
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        glViewport(0,0,w,h);
        glBindVertexArray(vao);
        for (GLenum cap : {GL_DEPTH_TEST,GL_STENCIL_TEST,GL_BLEND,GL_SCISSOR_TEST,
            GL_CULL_FACE,GL_DITHER,GL_FRAMEBUFFER_SRGB,GL_RASTERIZER_DISCARD,GL_COLOR_LOGIC_OP})
            glDisable(cap);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glActiveTexture(GL_TEXTURE0);
        glBindSampler(0,nearest);
        if (glGetError()!=GL_NO_ERROR || !source.read(ticket)) return false;
        GLint width=0,height=0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&height);
        const bool ready=width==1920 && height==1200 && glGetError()==GL_NO_ERROR;
        if (ready && pairs) {
            // The private worker owns the entire pbuffer. It always has
            // black bars, even after a previous general draw or seek.
            glClearColor(0,0,0,1);
            glClear(GL_COLOR_BUFFER_BIT);
            glViewport(0,30,960,540);
        }
        if (ready) glDrawArrays(GL_TRIANGLES,0,3);
        // Consume even a mismatched producer size. Never swap on failure.
        return source.finish(ticket) && ready;
    }
    bool close()
    {
        if (!context || eglGetCurrentContext()!=context) return false;
        glUseProgram(0);
        if (program) glDeleteProgram(program);
        if (clip.id) glDeleteProgram(clip.id);
        if (compact.id) glDeleteProgram(compact.id);
        if (vao) glDeleteVertexArrays(1,&vao);
        if (nearest) glDeleteSamplers(1,&nearest);
        context=EGL_NO_CONTEXT;
        program=vao=nearest=0;
        clip=compact={};
        return glGetError()==GL_NO_ERROR;
    }
private:
    EGLContext context=EGL_NO_CONTEXT;
    EGLSurface surface=EGL_NO_SURFACE;
    uint64_t binding=0;
    GLuint program=0,vao=0,nearest=0;
    struct WindowProgram {
        GLuint id=0;
        GLint bounds=-1,sampling=-1,gain=-1,coeff=-1;
    } clip,compact;
    bool failInit() { close(); return false; }
    GLint loc(const char* name) const { return glGetUniformLocation(program,name); }
    void general(const VideoView& v) {
        const auto& f=v.planes;
        const auto& b=v.target;
        glUniform4i(loc("target"),b.x,b.y,b.w,b.h);
        const auto& a=v.picture;
        glUniform4i(loc("picture"),a.x,a.y,a.w?a.w:f.width,a.h?a.h:f.height);
        glUniform1i(loc("hd"),f.matrix==n150_media::SdrMatrix::Limited709);
        glUniform1i(loc("shift"),f.ten && !f.v?6:0);
        glUniform1i(loc("fullRange"),f.fullRange?1:0);
        glUniform1i(loc("opacity"),GLint(v.opacity));
        glUniform1i(loc("scale10"),f.ten?4:1);
        glUniform1i(loc("separateUV"),f.v?1:0);
        GLint clips[64]{};
        for (unsigned i=0;i<v.count;++i) {
            const auto& r=v.visible[i];
            auto* p=clips+4*i;
            p[0]=r.x; p[1]=r.y; p[2]=r.w; p[3]=r.h;
        }
        glUniform4iv(loc("visible[0]"),v.count,clips);
    }
    // Only after full VideoView validation. A full clip is relative to
    // the picture, not to the pbuffer. Bars still read the actual desktop.
    static bool oneClip(const VideoView& v) {
        const auto& r=v.visible[0];
        const auto& b=v.target;
        const auto& a=v.picture;
        return v.count==1 && v.opacity==255 && !v.planes.v
            && r.x==b.x && r.y==b.y && r.w==b.w && r.h==b.h
            && b.w==(a.w?a.w:v.planes.width) && b.h==(a.h?a.h:v.planes.height);
    }
    void initWindow(const char* vs,WindowProgram& p,bool pairs) {
        static constexpr auto paired=R"GL(#version 330 core
uniform usampler2D luma,chroma;
uniform ivec4 sampling,gain,coeff;
out vec4 color;
void main() {
    ivec2 at=ivec2(gl_FragCoord.xy)-ivec2(0,30);
    int y=int(texelFetch(luma,at,0).g)>>sampling.z;
    ivec2 uv=ivec2(texelFetch(chroma,at,0).rg)>>sampling.z;
    ivec3 rgb=ivec3(coeff.x*uv.y,-coeff.y*uv.x-coeff.z*uv.y,coeff.w*uv.x);
    rgb=min(max(rgb+y*gain.x+gain.yzw,ivec3(0))>>sampling.w,ivec3(255));
    color=vec4(vec3(rgb)/255.,1.);
})GL";
        static constexpr auto fs=R"GL(#version 330 core
uniform sampler2D desk;
uniform usampler2D luma,chroma;
uniform ivec4 bounds,sampling,gain,coeff;
out vec4 color;
void main() {
    ivec2 p=2*ivec2(gl_FragCoord.xy)+ivec2(1);
    ivec2 q=p-bounds.xy;
    if(any(lessThan(q,ivec2(0))) || any(greaterThanEqual(q,bounds.zw))) {
        color=vec4(texelFetch(desk,p,0).rgb,1.);
        return;
    }
    ivec2 at=q+sampling.xy;
    int y=int(texelFetch(luma,at,0).r)>>sampling.z;
    ivec2 uv=ivec2(texelFetch(chroma,at>>1,0).rg)>>sampling.z;
    ivec3 rgb=ivec3(coeff.x*uv.y,-coeff.y*uv.x-coeff.z*uv.y,coeff.w*uv.x);
    rgb=min(max(rgb+y*gain.x+gain.yzw,ivec3(0))>>sampling.w,ivec3(255));
    color=vec4(vec3(rgb)/255.,1.);
})GL";
        const GLuint windowProgram=link(vs,pairs?paired:fs);
        if (!windowProgram) return;
        const GLint desk=glGetUniformLocation(windowProgram,"desk");
        const GLint y=glGetUniformLocation(windowProgram,"luma");
        const GLint uv=glGetUniformLocation(windowProgram,"chroma");
        p.bounds=glGetUniformLocation(windowProgram,"bounds");
        p.sampling=glGetUniformLocation(windowProgram,"sampling");
        p.gain=glGetUniformLocation(windowProgram,"gain");
        p.coeff=glGetUniformLocation(windowProgram,"coeff");
        if ((!pairs && (desk<0 || p.bounds<0)) || y<0 || uv<0 || p.sampling<0 || p.gain<0 || p.coeff<0) {
            glDeleteProgram(windowProgram);
            return;
        }
        p.id=windowProgram;
        glUseProgram(windowProgram);
        if (!pairs) glUniform1i(desk,0);
        glUniform1i(y,1);
        glUniform1i(uv,2);
    }
    void useWindow(const VideoView& v,const WindowProgram& p) const {
        const auto& f=v.planes;
        const auto& b=v.target;
        const int k=f.ten ? 4:1;
        using n150_media::detail::coefficients;
        const auto c=!f.fullRange ? coefficients<false,false>(f.matrix)
            : f.ten ? coefficients<true,true>(f.matrix):coefficients<false,true>(f.matrix);
        glUseProgram(p.id);
        if (p.bounds>=0) glUniform4i(p.bounds,b.x,b.y,b.w,b.h);
        glUniform4i(p.sampling,v.picture.x,v.picture.y,f.ten?6:0,f.ten?18:16);
        // Fold the neutral chroma, luma pedestal and rounding into
        // per-channel biases once per draw. Negative numerators remain
        // below one output unit even after adding the half-unit bias.
        const int base=32768*k-(f.fullRange?0:16*k*c.y),center=128*k;
        glUniform4i(p.gain,c.y,base-center*c.rv,base+center*(c.gu+c.gv),base-center*c.bu);
        glUniform4i(p.coeff,c.rv,c.gu,c.gv,c.bu);
    }
    static GLuint link(const char* vs,const char* fs) {
        const auto id=glCreateProgram();
        if (!id) return 0;
        GLint ok=0;
        if (attach(id,GL_VERTEX_SHADER,vs) && attach(id,GL_FRAGMENT_SHADER,fs)) {
            glLinkProgram(id);
            glGetProgramiv(id,GL_LINK_STATUS,&ok);
        }
        if (ok) return id;
        glDeleteProgram(id);
        return 0;
    }
    static bool attach(GLuint program,GLenum stage,const char* code) {
        const auto shader=glCreateShader(stage);
        if (!shader) return false;
        glShaderSource(shader,1,&code,nullptr);
        glCompileShader(shader);
        GLint ok=0;
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if (ok) glAttachShader(program,shader);
        glDeleteShader(shader);
        return ok!=0;
    }
    bool plane(unsigned unit,GLuint id,GLint width,GLint height,GLint format) const {
        if (!glIsTexture(id)) return false;
        glActiveTexture(GL_TEXTURE0+unit);
        glBindTexture(GL_TEXTURE_2D,id);
        glBindSampler(unit,nearest);
        GLint w=0,h=0,f=0,level=-1;
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
        glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&f);
        glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL,&level);
        return glGetError()==GL_NO_ERROR && w==width && h==height && f==format && !level;
    }
    static bool valid(const VideoView& v,uint64_t generation) {
        const auto& f=v.planes;
        const auto& b=v.target;
        if (generation!=v.generation || !f.y || !f.uv || f.y==f.uv
            || f.width<=0 || f.height<=0 || f.width>16384 || f.height>16384
            || (f.matrix!=n150_media::SdrMatrix::Limited601 && f.matrix!=n150_media::SdrMatrix::Limited709)
            || b.x< -16384 || b.y< -16384 || b.x>=1920 || b.y>=1200
            || b.w<1 || b.h<1 || b.w>16384 || b.h>16384 || v.count>16 || v.opacity>255) return false;
        const auto& a=v.picture;
        if ((a.x || a.y || a.w || a.h) && (a.x<0 || a.y<0 || a.w<1 || a.h<1
            || a.x>f.width-a.w || a.y>f.height-a.h)) return false;
        for (unsigned i=0;i<v.count;++i) {
            const auto& r=v.visible[i];
            if (r.x<0 || r.y<0 || r.x>=1920 || r.y>=1200 || r.w<=0 || r.h<=0
                || r.w>1920-r.x || r.h>1200-r.y || r.x<b.x || r.y<b.y
                || r.x+r.w>b.x+b.w || r.y+r.h>b.y+b.h) return false;
        }
        return true;
    }
};
}
