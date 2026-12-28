// SPDX-License-Identifier: MIT
// Run the FFmpeg producer and the EGL compositor in separate processes.
// The oracle reads an independent CLI decode and the final EGL surface.
#include "FramePublisher.h"
#include "../PlaneUpload.h"
#include <cerrno>
#ifdef N150_TEST_AREAS
#include "../../../../media/Run002ForkAreas.h"
#else
#include "PlaneChannel.h"
#endif
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#include <sys/wait.h>

static void require(bool ok,const char* why)
{
    if (!ok) {
        std::fprintf(stderr,"IPC FAIL %s errno=%d\n",why,errno);
        std::exit(1);
    }
}
#include "../AvScene.h"

namespace {
using namespace n150_ipc;
using namespace n150_gl;
constexpr int W=1920,H=1200;
constexpr const char* clips[]={"h2648","hevc8","vp98","av18","hevc10","vp910","av110"};
constexpr unsigned groups=sizeof(clips)/sizeof(clips[0]);

#ifdef N150_TEST_AREAS
using Channel=area::Endpoint;
using PlaneObject=area::Object;
constexpr unsigned expectedRejections=0; // Inject OS faults in the separate component test.
#else
using Channel=int;
constexpr unsigned expectedRejections=139;
static void testDisconnect()
{
    int fd[2];
    require(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,fd)==0,"disconnect pair");
    Order sender,consumer;
    require(sender.begin(1) && consumer.begin(1),"start");
    Frame f{};
    f.tag={1,1,100};
    f.abi=version;
    f.matrix=709;
    f.format=nv12;
    f.width=f.height=f.yPitch=f.uvPitch=16;
    f.bytes=sizeof(Frame)+16*24;
    PlaneObject original,mapped;
    require(original.make(f,[](uint8_t* y,uint8_t* uv) {
        memset(y,16,16*16);
        memset(uv,128,16*8);
        return true;
    }),"disconnect object");
    require(original.publish(fd[0],sender) && mapped.receive(fd[1],consumer),"disconnect in flight");
    require(!close(fd[1]),"drop peer");
    Tag ack{};
    require(recv(fd[0],&ack,sizeof(ack),0)==0 && !sender.release(ack) && sender.busy()
        && !sender.begin(2) && !sender.take({1,2,200}) && !close(fd[0]),"lost return");
    require(consumer.release(f.tag) && !consumer.take(f.tag) && !consumer.take({1,3,200})
        && !consumer.take({1,2,100}) && !consumer.take({1,2,99})
        && consumer.take({1,2,101}) && !consumer.release(f.tag),"stale, skipped and late");
    puts("PASS IPC controls lost_ack duplicate serial_gap previous_PTS repeated_PTS stale_release");
}

#endif

void produce(const Channel& socket)
{
    Order order;
#ifndef N150_TEST_AREAS
    PlaneObject old;
#endif
    for (unsigned g=1;g<=groups;++g) {
        require(order.begin(g),"producer generation");
        char name[64];
        snprintf(name,sizeof(name),"%s.mkv",clips[g-1]);
        auto issue=[&](AVFrame* frame,unsigned index) {
            require(frame->pts>=0 && frame->pts<=INT64_MAX/1000,"timestamp");
            const Tag tag{g,index+1,uint64_t(frame->pts)*1000};
            frame->crop_left=1+index%4;
            frame->crop_right=index%3;
            frame->crop_top=1+index/4;
            frame->crop_bottom=index%2;
            PlaneObject object;
            AVFrame invalid=*frame;
            invalid.crop_right=SIZE_MAX;
            require(!pack(object,&invalid,tag),"crop bound");
            invalid=*frame;
            invalid.flags|=AV_FRAME_FLAG_CORRUPT;
            require(!pack(object,&invalid,tag),"corrupt");
            require(pack(object,frame,tag),"pack decoded frame");
#ifdef N150_TEST_AREAS
            av_frame_unref(frame);
            require(object.publish(socket,order,system_time()+10000000)
                && !order.busy() && !order.take(tag),"area publish and release");
#else
            if (g==1 && !index) require(pack(old,frame,tag),"keep old production");
            av_frame_unref(frame);
            const int fd=object.descriptor();
            uint8_t zero=0;
            require(pwrite(fd,&zero,1,sizeof(Frame))<0 && errno==EPERM,"sealed source");
            if (!index) {
                // Three distinct corruptions and one real old-generation
                // object on the same connection. No GL work may follow.
                auto bad=object.frame();
                bad.tag.ptsUs+=1000;
                require(sendObject(socket,bad,fd),"mismatched metadata");
                bad=object.frame();
                bad.yPitch=1;
                require(sendObject(socket,bad,fd),"short stride");
                int writable=memfd_create("n150-mutable",MFD_CLOEXEC|MFD_ALLOW_SEALING);
                require(writable>=0 && !ftruncate(writable,object.frame().bytes)
                    && sendObject(socket,object.frame(),writable) && !close(writable),"writable");
                if (g>1) require(sendObject(socket,old.frame(),old.descriptor()),"old generation");
            }
            require(object.publish(socket,order) && !object.publish(socket,order)
                && !order.begin(g+1),"single in-flight frame");
            // Duplicate after the valid object, before its acknowledgement.
            require(sendObject(socket,object.frame(),fd),"send duplicate");
            Tag ack{};
            require(recv(socket,&ack,sizeof(ack),MSG_TRUNC)==ssize_t(sizeof(ack)),"ack");
            auto stale=ack;
            --stale.serial;
            require(!order.release(stale) && order.release(ack) && !order.release(ack),"ack identity");
#endif
        };
        require(decodeDesktopClip(name,issue)==16 && !order.busy(),"decode complete");
    }
#ifndef N150_TEST_AREAS
    require(!close(socket),"producer close");
#endif
}

// Compare against a separately decoded compact NV12/P010 stream. The
// extra CPU bitmap here exists only in the verification program.
struct Reference {
    std::vector<uint8_t> bytes;
    std::vector<uint32_t> rgb;
    void read(FILE* file,const PlaneObject& object,unsigned g,unsigned i)
    {
        const auto& f=object.frame();
        const uint64_t expectedUs=((i+(i>=8?2:0))*1000+15)/30*1000;
        require(f.tag.equals({g,i+1,expectedUs}) && f.left==1+i%4 && f.right==i%3
            && f.top==1+i/4 && f.bottom==i%2 && f.format==(g>4?p010:nv12)
            && f.matrix==709 && f.width==128 && f.height==80,"frame metadata");
        const unsigned row=f.width*(g>4?2:1);
        bytes.resize(row*f.height*3/2);
        require(fread(bytes.data(),1,bytes.size(),file)==bytes.size(),"oracle read");
        const auto& l=object.layout();
        for (unsigned y=0;y<f.height*3/2;++y) {
            auto pos=y<f.height ? l.yOffset+y*l.yPitch : l.uvOffset+(y-f.height)*l.uvPitch;
            require(!memcmp(bytes.data()+y*row,object.pixels()+pos,row),"independent YUV");
        }
        const n150_media::LinearSurface compact{bytes.size(),0,row*f.height,
            f.width,f.height,row,row,g>4};
        rgb.resize(f.width*f.height);
        n150_media::detail::writeBgraScalar<n150_media::VideoRotation::None>(bytes.data(),
            compact,n150_media::SdrMatrix::Limited709,reinterpret_cast<uint8_t*>(rgb.data()),f.width*4);
    }
};

void clear(unsigned pixel)
{
    glClearColor(float(pixel>>16)/255.f,float((pixel>>8)&255)/255.f,float(pixel&255)/255.f,1);
    glClear(GL_COLOR_BUFFER_BIT);
}

void compose(const Channel& socket)
{
    const auto d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
    require(d && eglInitialize(d,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API),"EGL");
    EGLConfig cfg{};
    EGLint n=0;
    const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    require(eglChooseConfig(d,attr,&cfg,1,&n) && n==1,"config");
    const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
    const EGLint size[]={EGL_WIDTH,H,EGL_HEIGHT,W,EGL_NONE};
    const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
    const auto writer=eglCreateContext(d,cfg,EGL_NO_CONTEXT,profile);
    const auto reader=eglCreateContext(d,cfg,writer,profile);
    const auto scratch=eglCreatePbufferSurface(d,cfg,tiny);
    const auto output=eglCreatePbufferSurface(d,cfg,size);
    require(reader && writer && scratch && output,"contexts");
    auto read=[&]{ require(eglMakeCurrent(d,output,output,reader),"reader"); };
    auto write=[&]{ require(eglMakeCurrent(d,scratch,scratch,writer),"writer"); };
    read();
    const char *driver,*renderer;
    require(currentAdapter(driver,renderer)==Adapter::Software,"software only");
    printf("IPC driver=%s renderer=%s\n",driver,renderer);
    Order order;
    DesktopVideo gl;
    PlaneUpload upload;
    Exchange desk;
    Reference ref;
    std::vector<uint32_t> fb(W*H);
    unsigned total=0,rejected=0;
    uint64_t yuv=0;
    for (unsigned g=1;g<=groups;++g) {
        require(order.begin(g) && !order.begin(g),"reader generation");
        char path[64];
        snprintf(path,sizeof(path),"%s.raw",clips[g-1]);
        auto* raw=fopen(path,"rb");
        require(raw,"oracle open");
        read();
        require(!gl.init(g) && gl.init(g,Adapter::Software),"reject Iris");
        write();
        require(desk.create(reader,W,H),"desktop");
        glDisable(GL_DITHER);
#ifndef N150_TEST_AREAS
        auto reject=[&] {
            PlaneObject invalid;
            require(!invalid.receive(socket,order) && !invalid.pixels(),"bad frame rejected");
            ++rejected;
        };
        for (unsigned i=0;i<3+(g>1);++i) reject();
#endif
        for (unsigned i=0;i<16;++i) {
            PlaneObject object;
#ifdef N150_TEST_AREAS
            require(object.acquire(socket,order,system_time()+10000000) && order.busy(),"area acquire");
#else
            require(object.receive(socket,order) && order.busy(),"frame receive");
#endif
            const auto& f=object.frame();
            ref.read(raw,object,g,i);
            yuv+=ref.bytes.size();
#ifndef N150_TEST_AREAS
            reject();
#endif
            require(order.owns(f.tag) && !order.begin(g+1),"retain frame across duplicate");
            const int angle=i%2 ? 270 : 90;
            const int left=300+int(i)*31,span=80+int(i)*5;
            const bool fullscreen=i%4==2;
            const int top=fullscreen ? 0 : 60;
            const int height=H-2*top;
            const unsigned background=0x102040+g*0x010000+i;
            write();
            require(desk.begin(),"begin");
            glDisable(GL_SCISSOR_TEST);
            clear(background);
            if (!fullscreen) {
                glEnable(GL_SCISSOR_TEST);
                glScissor(left,0,span,H);
                clear(0x7534bf);
                glDisable(GL_SCISSOR_TEST);
            }
            Ticket ticket{};
            require(desk.publish(ticket),"desktop publish");
            read();
            VideoView view{};
            view.generation=g-1;
            require(!stageFrame(object,order,upload,view),"stale upload");
            view.generation=g;
            view.target={0,top,W,height};
            view.visible[0]={0,top,fullscreen?W:left,height};
            view.visible[1]={left+span,top,W-left-span,height};
            view.count=fullscreen ? 1 : 2;
            require(stageFrame(object,order,upload,view),"Y + UV texture upload");
            const auto& a=view.picture;
            require(a.x==int(f.left) && a.y==int(f.top) && a.w==int(f.width-f.left-f.right)
                && a.h==int(f.height-f.top-f.bottom),"crop");
            auto bad=view;
            --bad.generation;
            require(!gl.draw(desk,ticket,g,angle,&bad) && desk.state()==State::Ready,"stale draw");
            require(gl.draw(desk,ticket,g,angle,&view) && desk.state()==State::Draining,"draw");
            require(!gl.draw(desk,ticket,g,angle,&view),"duplicate draw");
            glReadPixels(0,0,H,W,GL_BGRA,GL_UNSIGNED_BYTE,fb.data());
            require(glGetError()==GL_NO_ERROR,"pbuffer output");
            for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
                const int dx=angle==90?H-1-y:y,dy=angle==90?x:W-1-x;
                const unsigned seen=fb[(W-1-dy)*H+dx]&0xffffff;
                unsigned expected=background;
                if (!fullscreen && x>=left && x<left+span) expected=0x7534bf;
                else if (y>=top && y<top+height) {
                    const unsigned sx=a.x+(2*x+1)*a.w/(2*W);
                    const unsigned sy=a.y+(2*(y-top)+1)*a.h/(2*height);
                    expected=ref.rgb[sy*f.width+sx]&0xffffff;
                }
                require(seen==expected,"visible pixel");
            }
            write();
            const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
            while (!desk.reclaim(ticket)) {
                require(desk.state()==State::Draining && std::chrono::steady_clock::now()<until,"fence");
                std::this_thread::yield();
            }
            read();
#ifdef N150_TEST_AREAS
            require(object.release(order,f.tag,system_time()+10000000),"area reader release");
#else
            require(order.release(f.tag),"consumed object");
            require(send(socket,&f.tag,sizeof(f.tag),MSG_NOSIGNAL)==ssize_t(sizeof(f.tag)),"frame release");
#endif
            require(!stageFrame(object,order,upload,view),"consumed object");
            ++total;
        }
        require(fgetc(raw)==EOF && feof(raw) && !ferror(raw) && !fclose(raw),"oracle end");
        write();
        require(desk.destroy(),"desktop release");
        read();
        require(gl.close() && upload.close(),"generation drain");
        printf("PASS IPC clip=%s generation=%u frames=16 90=8 270=8 fullscreen=4 YUV=EXACT\n",
            clips[g-1],g);
    }
#ifndef N150_TEST_AREAS
    uint8_t byte=0;
    require(recv(socket,&byte,1,0)==0 && !close(socket),"end of stream");
#endif
    require(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
        && eglDestroyContext(d,reader) && eglDestroyContext(d,writer)
        && eglDestroySurface(d,output) && eglDestroySurface(d,scratch)
        && eglTerminate(d) && eglReleaseThread(),"shutdown");
    require(total==112 && rejected==expectedRejections && yuv==2457600,"totals");
    printf("IPC output=pbuffer frames=%u rejected_messages=%u YUV_bytes=%llu RGB_pixels=%u\n",
        total,rejected,static_cast<unsigned long long>(yuv),W*H*total);
}
}

int main()
{
#ifdef N150_TEST_AREAS
    require(n150_ipc::area::runPair([](const Channel& port) { produce(port); return true; },
        [](const Channel& port) { compose(port); return true; }),"area workers");
#else
    int pair[2];
    require(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,pair)==0,"socket pair");
    // Fork before initializing EGL or FFmpeg. Each endpoint exclusively
    // owns its own APIs. No GL handle can be interpreted in the peer.
    const auto child=fork();
    require(child>=0,"fork");
    if (!child) {
        require(!close(pair[0]),"decoder close peer");
        produce(pair[1]);
        return 0;
    }
    require(!close(pair[1]),"compositor close peer");
    testDisconnect();
    compose(pair[0]);
    int status=0;
    require(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0,"decoder exit");
#endif
    puts("PASS IPC processes=2 fences=112 CPU_decode=FFmpeg GL=llvmpipe VCS=NOT_RUN PANEL=NOT_RUN");
}
