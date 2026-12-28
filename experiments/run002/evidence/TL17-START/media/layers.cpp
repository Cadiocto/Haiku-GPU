// SPDX-License-Identifier: MIT
// Real queue, receipt checker and rotated desktop copies. All producers are synthetic.
#include "media/Run002SurfaceQueue.h"
#include "rcs/RcsStage.h"
#include "app_server/N150TiledRenderer.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
using namespace n150_media;
using namespace n150_render;
using n150_copy::kRcsColor;
using n150_copy::kRcsPoison;
using n150_copy::checkRcsProof;
using n150_copy::RcsCheck;
using Bytes=std::vector<uint8_t>;
using Q=SurfaceQueue<2>;
using X=DesktopQueue::Transfer;
constexpr unsigned w=1920,h=1200,pitch=w*4+32,panel=h*4;
constexpr int64_t pts=40000;
constexpr uint8_t guard=0x65;
constexpr Rect box{883,1113,32,32},full{0,0,w,h};

struct Pattern {
    unsigned scale,step;
    int samples[4][3];
    uint8_t rgb[4][4]{};
    Pattern(bool deep,bool hd):scale(deep?4u:1u),step(deep?2u:1u) {
        const int base[4][3]={{16,128,128},{65,97,195},{166,165,89},{235,128,128}};
        for(int i=0;i<4;i++) {
            for(int j=0;j<3;j++)
                samples[i][j]=base[i][j]*int(scale)+(deep && (i==1 || i==2) ? j+1:0);
            const double kr=hd?.2126:.299,kb=hd?.0722:.114;
            const double y=(samples[i][0]/double(scale)-16)/219;
            const double b=y+2*(1-kb)*(samples[i][1]/double(scale)-128)/224;
            const double r=y+2*(1-kr)*(samples[i][2]/double(scale)-128)/224;
            const double g=(y-kr*r-kb*b)/(1-kr-kb);
            auto convert=[](double x){return uint8_t(std::clamp(std::lround(255*x),0L,255L));};
            rgb[i][0]=convert(b);rgb[i][1]=convert(g);rgb[i][2]=convert(r);rgb[i][3]=255;
        }
    }
    unsigned index(unsigned x,unsigned y) const {return ((x/62)+3*(y/38))%4;}
    Bytes paint(LinearStorage s) const {
        Bytes ref(w*h*3/2*step);
        auto code=[&](uint8_t* addr,unsigned i,unsigned k,unsigned refOffset) {
            unsigned v=samples[i][k];
            ref[step*refOffset]=uint8_t(v);
            if(step==2) {
                ref[step*refOffset+1]=uint8_t(v>>8);
                v=(v<<6)|37; // unused P010 bits deliberately nonzero
                addr[1]=uint8_t(v>>8);
            }
            addr[0]=uint8_t(v);
        };
        const auto& l=s.layout;
        for(unsigned y=0;y<h;y++) for(unsigned x=0;x<w;x++){
            const auto idx=index(x,y);
            code(s.base+l.yOffset+y*l.yPitch+x*step,idx,0,y*w+x);
            if((x|y)&1u) continue;
            uint8_t* p=s.base+l.uvOffset+(y/2)*l.uvPitch+x*step;
            unsigned n=(y/2)*(w/2)+x/2;
            code(p,idx,1,w*h+n);
            code(p+step,idx,2,w*h+w*h/4+n);
        }
        return ref;
    }
};

// Directed edges, in doubled coordinates. See tests/run002_rcs.cpp.
bool inside(unsigned v,int x,int y) {
    constexpr int p[][2]={{8,8},{56,8},{56,56},{8,56}};
    for(unsigned i=0;i<3;i++) {
        const auto& a=p[(v+i)%4];const auto& b=p[(v+(i+1)%3)%4];
        if((b[0]-a[0])*(2*y+1-a[1]) <= (b[1]-a[1])*(2*x+1-a[0])) return false;
    }
    return true;
}

void run(bool deep,bool hd,unsigned rot) {
    const Pattern scene(deep,hd);
    const unsigned row=w*scene.step+64,uv=32+row*h+48,len=uv+row*(h/2)+48;
    LinearSurface layout{len,32,uv,w,h,row,row,deep};
    Bytes a(len,guard),b(len,guard),frame(pitch*h+32,guard),scan(panel*w+64,guard),direct(scan);
    LinearStorage pool[]={{a.data(),len,layout},{b.data(),len,layout}};
    Surface logical{frame.data(),frame.size(),w,h,pitch},front{scan.data()+32,panel*w,h,w,panel};
    DesktopQueue desktop;
    Q q;
    Q::Ticket stale,t;
    LinearStorage s{};
    Q::Frame f{};
    int64_t wait=0;
    Q::Status state=Q::Status::Pending;
    Q::Producer fence{&state,[](void* p,Q::Ticket,const LinearStorage&) {return *static_cast<Q::Status*>(p);}};
    assert(q.configure(pool) && q.beginFenced(200000,fence,stale,s));
    assert(q.completeFenced(stale,nullptr,0)==Q::Completion::Pending);
    q.seek();
    assert(!q.close() && q.begin(0,t,s) && s.base==b.data());
    auto ref=scene.paint(s);
    assert(q.complete(t,ref.data(),ref.size())==Q::Completion::Ready);
    assert(q.poll(20000,20000,false,wait,f)==Q::Event::Late);
    assert(q.begin(pts,t,s) && s.base==b.data());
    assert(q.complete(t,ref.data(),ref.size())==Q::Completion::Ready);
    state=Q::Status::CpuVisible;
    assert(q.completeFenced(stale,nullptr,0)==Q::Completion::Discarded);
    assert(q.poll(pts-1,20000,false,wait,f)==Q::Event::Wait && wait==1);
    assert(q.poll(pts,20000,false,wait,f)==Q::Event::Display && f.pts==pts);
    auto matrix=hd?SdrMatrix::Limited709:SdrMatrix::Limited601;
    assert(!q.copyBgra(stale,matrix,frame.data(),frame.size(),pitch));
    assert(q.copyBgra(f.ticket,matrix,frame.data(),frame.size(),pitch));
    assert(q.copyBgra(f.ticket,matrix,direct.data()+32,panel*w,panel,
        rot==90?VideoRotation::Right:VideoRotation::Left));
    for(unsigned y=0;y<h;y++) {
        for(unsigned x=0;x<w;x++){
            const auto* expected=scene.rgb[scene.index(x,y)];
            const auto* actual=frame.data()+y*pitch+4*x;
            for(int k=0;k<4;k++) assert(std::abs(actual[k]-int(expected[k]))<=(k==3?0:1));
            const unsigned pos=rot==90?x*h+h-1-y:(w-1-x)*h+y;
            assert(!memcmp(actual,direct.data()+32+pos*4,4));
        }
        for(unsigned x=w*4;x<pitch;x++) assert(frame[y*pitch+x]==guard);
    }
    DesktopQueue::Receipt r{};
    auto present=[&](uint64_t gen,DesktopQueue::Completion c,const Rect* region,size_t n){
        return desktop.presentCompleted(logical,front,rot,gen,c,region,n,r);
    };
    assert(present(2,{2,true},&full,1)==X::Published && r.pixels==w*h && scan==direct);
    assert(q.release(f.ticket) && q.idle());
    const auto fixed=frame;
    for(unsigned v=0;v<4;v++) {
        uint32_t pixels[1024];
        for(int j=0;j<1024;j++) pixels[j]=inside(v,j%32,j/32)?kRcsColor:kRcsPoison;
        uint32_t seq=100+v,nonce=301+v,receipt[]{seq,~seq,nonce,~nonce};
        auto proof=[&](bool done,bool visible){
            return checkRcsProof(pixels,receipt,v,seq,nonce,done,visible);
        };
        assert(proof(false,true)==RcsCheck::Pending && proof(true,false)==RcsCheck::Pending);
        receipt[2]^=1; assert(proof(true,true)==RcsCheck::Pending); receipt[2]^=1;
        pixels[0]=kRcsColor;
        assert(proof(true,true)==RcsCheck::PixelMismatch);
        pixels[0]=kRcsPoison;
        assert(proof(true,true)==RcsCheck::PixelMatch);
        const auto old=scan;
        std::copy(fixed.begin(),fixed.end(),frame.begin());
        for(unsigned j=0;j<1024;j++) if(pixels[j]==kRcsColor) {
            unsigned x=box.x+j%32,y=box.y+j/32;
            memcpy(frame.data()+y*pitch+4*x,&pixels[j],4);
        }
        assert(present(2,{2,false},&box,1)==X::Held && old==scan);
        assert(present(2,{1,true},&box,1)==X::Held && old==scan);
        const Rect region[]={box,{box.x+1,box.y+1,16,16}};
        assert(present(2,{2,true},region,2)==X::Published && r.pixels==1024);
        Bytes gold=direct;
        for(unsigned j=0;j<1024;j++) if(inside(v,j%32,j/32)) {
            unsigned x=box.x+j%32,y=box.y+j/32;
            const unsigned pos=rot==90?x*h+h-1-y:(w-1-x)*h+y;
            memcpy(gold.data()+32+4*pos,&kRcsColor,4);
        }
        assert(scan==gold);
    }
    assert(q.begin(pts+1,t,s));
    assert(scene.paint(s)==ref);
    // Flip one active bit of the last V sample, including P010's six unused bits in the offset.
    s.base[layout.uvOffset+(h/2-1)*layout.uvPitch+(w-1)*scene.step]^=(deep?64:1);
    assert(q.complete(t,ref.data(),ref.size())==Q::Completion::Mismatch);
    assert(q.idle() && q.close() && desktop.close());
}
int main() {
    for(bool deep:{false,true}) for(bool hd:{false,true}) for(unsigned angle:{90u,270u})
        run(deep,hd,angle);
    puts("PASS CPU only: NV12/P010 x 601/709 x 90/270, 8 video frames + 32 RCS overlays in RAM");
    puts("PASS 8 seek/fence, 8 late, 8 mismatches, 128 RCS negatives, 64 held partial updates");
    puts("No physical rendering, decode, vblank or frame timing measured.");
}
