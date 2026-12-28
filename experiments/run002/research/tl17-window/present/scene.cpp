// SPDX-License-Identifier: MIT
// Test-only reader. RGB readback is confined to this independent oracle.
#include "PlaneUpload.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>
static void require(bool ok,const char* why)
{
    if (!ok) {
        fprintf(stderr,"failure: %s, GL=%x EGL=%x\n",why,glGetError(),eglGetError());
        std::exit(1);
    }
}
#include "../WindowTest.h"
using namespace n150_gl;
using namespace n150_media;
#ifdef N150_AVFRAME
#include "AvScene.h"
#endif
static constexpr int W=1920,H=1200;
static constexpr uint64_t generation=21;
static uint32_t background(int i) { return 0x112237u+unsigned(i)*0x10000u; }
static void clear(uint32_t rgb)
{
    glClearColor(float(rgb>>16)/255.f,float((rgb>>8)&255)/255.f,float(rgb&255)/255.f,1);
    glClear(GL_COLOR_BUFFER_BIT);
}
static bool in(Box b,int x,int y) { return x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h; }
struct Clip {
    LinearSurface s{};
    std::vector<uint8_t> bytes;
    std::vector<uint32_t> rgb;
    void create(int i,bool ten,bool large,SdrMatrix matrix,FILE* decoded,bool crop)
    {
        unsigned w=large?1920:127,h=large?(crop?1088:1080):73;
        const unsigned step=ten?2:1, yp=(w+13)*step, uvp=((w+1)/2+11)*step*2;
        const unsigned uv=64+yp*h;
        s={uv+uvp*((h+1)/2),64,uv,w,h,yp,uvp,ten};
        bytes.assign(s.bytes,0xff);
        auto sample=[&](size_t offset,unsigned value) {
            if (ten) {
                unsigned packed=((value%1024u)<<6)|63u;
                bytes.at(offset)=packed&255u;
                bytes.at(offset+1)=packed>>8;
            } else bytes.at(offset)=value&255u;
        };
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x)
            sample(s.yOffset+y*yp+x*step,13*x+29*y+31*i);
        for(unsigned y=0;y<(h+1)/2;++y) for(unsigned x=0;x<(w+1)/2;++x) {
            sample(uv+y*uvp+2*x*step,59*x+23*y+3*i);
            sample(uv+y*uvp+(2*x+1)*step,7*x+55*y+37*i);
        }
        if(decoded) {
            require(!ten && large && matrix==SdrMatrix::Limited709,"clip type");
            // Read only visible lines. The patterned guard rows must never be shown.
            for(unsigned y=0;y<1080;++y)
                require(fread(bytes.data()+s.yOffset+y*yp,1,w,decoded)==w,"decoded Y");
            for(unsigned y=0;y<540;++y)
                require(fread(bytes.data()+s.uvOffset+y*uvp,1,w,decoded)==w,"decoded UV");
        }
        rgb.resize(w*h);
        n150_media::detail::writeBgraScalar<VideoRotation::None>(bytes.data(),s,matrix,
            reinterpret_cast<uint8_t*>(rgb.data()),w*4);
    }
};

int main(int argc,char** argv)
{
    const bool windowed=argc==2 && !strcmp(argv[1],"--window");
    const bool iris=argc==2 && !strcmp(argv[1],"--require-iris");
    require(argc==1 || windowed || iris,"usage with --window or --require-iris");
    if (windowed) {
        x11=XOpenDisplay(nullptr);
        require(x11,"display");
        const int screen=XDefaultScreen(x11);
        visual=XVisualIDFromVisual(XDefaultVisual(x11,screen));
        window=XCreateSimpleWindow(x11,XDefaultRootWindow(x11),0,0,H,W,0,0,0);
        require(window && XMapRaised(x11,window),"map");
        XSync(x11,0);
    }
    const auto d=windowed ? eglGetDisplay(x11) :
        eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    require(d && eglInitialize(d,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API),"EGL");
    EGLConfig cfg{},options[256]{};
    EGLint n=0;
    const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT|(windowed?EGL_WINDOW_BIT:0),
        EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,
        EGL_ALPHA_SIZE,8,EGL_NONE};
    require(eglChooseConfig(d,attr,options,256,&n),"config");
    for(int i=0;i<n && !cfg;++i) {
        EGLint id=0;
        if(!windowed || (eglGetConfigAttrib(d,options[i],EGL_NATIVE_VISUAL_ID,&id)
            && static_cast<unsigned long>(id)==visual)) cfg=options[i];
    }
    require(cfg,"visual");
    const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    const EGLint size[]={EGL_WIDTH,H,EGL_HEIGHT,W,EGL_NONE};
    const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
    const auto writer=eglCreateContext(d,cfg,EGL_NO_CONTEXT,profile);
    const auto reader=eglCreateContext(d,cfg,writer,profile);
    const auto scratch=eglCreatePbufferSurface(d,cfg,tiny);
    const auto output=windowed?eglCreateWindowSurface(d,cfg,window,nullptr):eglCreatePbufferSurface(d,cfg,size);
    require(reader && writer && scratch && output,"contexts");
    auto read=[&]{ require(eglMakeCurrent(d,output,output,reader),"reader"); };
    auto write=[&]{ require(eglMakeCurrent(d,scratch,scratch,writer),"writer"); };
    auto close=[&]{
        require(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
            && eglDestroyContext(d,reader) && eglDestroyContext(d,writer)
            && eglDestroySurface(d,output) && eglDestroySurface(d,scratch)
            && eglTerminate(d) && eglReleaseThread(),"shutdown");
        if(windowed) { XDestroyWindow(x11,window); XCloseDisplay(x11); }
    };
    read();
    const char *driver,*renderer;
    const auto adapter=currentAdapter(driver,renderer);
    printf("DESKVIDEO driver=%s renderer=%s\n",driver?driver:"?",renderer?renderer:"?");
    DesktopVideo gl;
    if (iris && adapter!=Adapter::Iris) {
        require(!gl.init(generation),"must refuse software Iris");
        close(); return 77;
    }
    require(gl.init(generation,iris?Adapter::Iris:Adapter::Software),"init");
    PlaneUpload upload;
    Exchange desk;
    write();
    require(desk.create(reader,W,H),"desktop");
    glDisable(GL_DITHER);
    std::vector<uint32_t> fb(W*H);
    Clip clip;
    unsigned controls=0,draws=0;
    const bool crop=std::getenv("DESKVIDEO_CROP")!=nullptr;
    unsigned cropRejects=0;
    const char* path=std::getenv("DESKVIDEO_NV12");
    FILE* movie=path?std::fopen(path,"rb"):nullptr;
    require(!path || movie,"open raw stream");
    for(int i=0;i<(movie?22:18);++i) {
        const int angle=i%2?270:90;
        const bool large=i>=10,ten=i<18 && bool((i-2)&2);
        const auto matrix=(i>=18 || ((i-2)&4))?SdrMatrix::Limited709:SdrMatrix::Limited601;
        const Box cover{420+i*7,0,172,H};
        write();
        require(desk.begin(),"begin");
        glDisable(GL_SCISSOR_TEST);
        clear(background(i));
        glEnable(GL_SCISSOR_TEST);
        glScissor(cover.x,cover.y,cover.w,cover.h);
        clear(0xf25544u);
        glDisable(GL_SCISSOR_TEST);
        Ticket t{};
        require(desk.publish(t),"producer fence");
        read();
        VideoView v{};
        if(i>=2) {
            clip.create(i,ten,large,matrix,i>=18?movie:nullptr,crop);
            v.generation=generation;
            if(crop) v.picture=large?Box{0,0,W,1080}:Box{3,5,121,65};
            require(!upload.stage(clip.bytes.data(),clip.bytes.size()-1,clip.s,matrix,v.planes),"short");
            require(upload.stage(clip.bytes.data(),clip.bytes.size(),clip.s,matrix,v.planes),"stage");
            v.target=large?Box{0,60,W,1080}:Box{-17,133,1587,927};
            v.visible[0]={0,v.target.y,cover.x,v.target.h};
            v.visible[1]={cover.x+cover.w,v.target.y,v.target.x+v.target.w-cover.x-cover.w,v.target.h};
            v.count=2;
            auto reject=[&](VideoView bad){
                require(!gl.draw(desk,t,generation,angle,&bad) && desk.state()==State::Ready,"reject");
                ++controls;
            };
            auto bad=v; bad.generation--; reject(bad);
            bad=v; bad.count=17; reject(bad);
            bad=v; bad.visible[0].y--; reject(bad);
            bad=v; bad.planes.ten=!ten; reject(bad);
            bad=v; bad.planes.uv=bad.planes.y; reject(bad);
            if(crop) {
                for(Box box : {Box{-1,0,1,1},Box{0,-1,1,1},Box{0,0,1,0},Box{0,0,0,1},
                    Box{1,0,0,0},Box{0,0,-1,1},Box{0,0,1,-1},Box{0,0,v.planes.width+1,1},
                    Box{0,1,1,v.planes.height},Box{INT32_MAX,0,1,1},Box{0,0,1,INT32_MAX}}) {
                    bad=v; bad.picture=box;
                    require(!gl.draw(desk,t,generation,angle,&bad) && desk.state()==State::Ready,
                        "invalid crop");
                    ++cropRejects;
                }
            }
        }
        require(!gl.draw(desk,t,generation+1,angle,nullptr)
            && !gl.draw(desk,t,generation,180,nullptr)
            && !gl.draw(desk,{t.texture,t.serial+1},generation,angle,nullptr)
            && desk.state()==State::Ready,"stale identity");
        controls+=3;
        require(gl.draw(desk,t,generation,angle,i<2?nullptr:&v),"compose");
        require(!gl.draw(desk,t,generation,angle,nullptr),"consumed");
        ++draws;
        _XImage* image=nullptr;
        if(windowed) {
            require(eglSwapBuffers(d,output) && eglWaitClient(),"window present");
            XSync(x11,0);
            image=XGetImage(x11,window,0,0,H,W,0xffffffUL,2);
            require(image,"window image");
        } else {
            glReadPixels(0,0,H,W,GL_BGRA,GL_UNSIGNED_BYTE,fb.data());
            require(glGetError()==GL_NO_ERROR,"pbuffer image");
        }
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
            const int dx=angle==90?H-1-y:y,dy=angle==90?x:W-1-x;
            const unsigned seen=image?unsigned(XGetPixel(image,dx,dy)):fb[(W-1-dy)*H+dx]&0xffffff;
            uint32_t want=background(i);
            if(in(cover,x,y)) want=0xf25544;
            else if(i>=2 && in(v.target,x,y)) {
                const auto& b=v.target;
                const int left=crop && !large?3:0,top=crop && !large?5:0;
                const int width=large?1920:(crop?121:127),height=large?1080:(crop?65:73);
                unsigned sx=left+unsigned((2LL*(x-b.x)+1)*width/(2*b.w));
                unsigned sy=top+unsigned((2LL*(y-b.y)+1)*height/(2*b.h));
                want=clip.rgb.at(sy*clip.s.width+sx)&0xffffff;
            }
            if(seen!=want) {
                fprintf(stderr,"frame %d at %d,%d actual=%x reference=%x\n",i,x,y,seen,want);
                return 1;
            }
        }
        if(image) XDestroyImage(image);
        write();
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while(!desk.reclaim(t)) {
            require(desk.state()==State::Draining && std::chrono::steady_clock::now()<until,"fence");
            std::this_thread::yield();
        }
    }
    if (movie) {
        require(fgetc(movie)==EOF && feof(movie) && !ferror(movie),"stream length");
        fclose(movie);
        require(draws==22 && controls==166,"complete run");
    } else require(draws==18 && controls==134,"pattern run");
#ifdef N150_AVFRAME
#include "avscene.inc"
#endif
    require(desk.destroy(),"desktop release");
    read();
    require(upload.close() && gl.close(),"GL release");
    close();
    require(cropRejects==(crop?(draws-2)*11:0),"crop controls");
    printf("PASS DESKVIDEO%s frames=%u RGB=%u negative=%u X11=%d native_N150_unverified=1\n",
        crop?"_CROP":"",draws,draws*W*H,controls+cropRejects,windowed);
}
