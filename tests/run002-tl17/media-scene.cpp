// SPDX-License-Identifier: MIT
// CPU FFmpeg frames, CPU RCS reference and the real list renderer on a
// simulated ring. Report RAM presentation only. No target or display access.
#include "media/Run002SurfaceQueue.h"
#include "rcs/RcsStage.h"
#include "app_server/N150TiledRenderer.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace n150_media;
using namespace n150_render;
using namespace n150_copy;
using Bytes=std::vector<uint8_t>;
using Pixels=std::vector<uint32_t>;
using Queue=SurfaceQueue<2>;
using Clock=std::chrono::steady_clock;
using Op=TiledRenderer::Op;
unsigned tl17Packets=0,tl17Expected=0;
bool tl17LoseReply=false;

namespace {
constexpr unsigned W=1920,H=1200,w=128,h=80,guard=16;
constexpr uint32_t sentinel=0x63821da7;
static bool triangle(unsigned v,int x,int y)
{
    const int p[][2]={{8,8},{56,8},{56,56},{8,56}};
    for (unsigned i=0;i<3;i++) {
        const auto& a=p[(v+i)%4];
        const auto& b=p[(v+(i+1)%3)%4];
        if ((b[0]-a[0])*(2*y+1-a[1]) <= (b[1]-a[1])*(2*x+1-a[0])) return false;
    }
    return true;
}
static long long us(Clock::time_point from,Clock::time_point to)
{
    return std::chrono::duration_cast<std::chrono::microseconds>(to-from).count();
}
static unsigned read32(FILE* in)
{
    uint32_t v=0;
    assert(fread(&v,sizeof(v),1,in)==1);
    return v;
}

static void clip(FILE* in,TiledRenderer& blit,unsigned id)
{
    const unsigned step=read32(in);
    assert(step==1 || step==2);
    const unsigned row=w*step,uv=row*h,len=uv*3/2;
    LinearSurface format{len,0,uv,w,h,row,row,step==2};
    Bytes pageA(len),pageB(len),ref(len);
    LinearStorage pool[]={{pageA.data(),len,format},{pageB.data(),len,format}};
    Queue q;
    assert(q.configure(pool));
    DesktopQueue desktop;
    Pixels rgb(w*h),image(W*H),cpu(W*H),scan(H*W+2*guard,sentinel),gold=scan;
    Surface back{reinterpret_cast<uint8_t*>(image.data()),image.size()*4,W,H,W*4};
    Surface front{reinterpret_cast<uint8_t*>(scan.data()+guard),H*W*4,H,W,H*4};
    const Rect full{0,0,W,H};
    using Result=DesktopQueue::Transfer;
    uint64_t generation=0;
    for (unsigned i=0;i<16;++i) {
        const int64_t pts=int64_t(read32(in))*1000;
        Queue::Ticket token{};
        LinearStorage storage{};
        assert(q.begin(pts,token,storage));
        assert(fread(ref.data(),1,len,in)==len && fread(storage.base,1,len,in)==len);
        const auto start=Clock::now();
        assert(q.complete(token,ref.data(),len)==Queue::Completion::Ready);
        Queue::Frame frame{};
        int64_t wait=0;
        assert(q.poll(pts,20000,false,wait,frame)==Queue::Event::Display && frame.pts==pts);
        assert(q.copyBgra(frame.ticket,SdrMatrix::Limited709,reinterpret_cast<uint8_t*>(rgb.data()),rgb.size()*4,w*4));
        assert(q.release(frame.ticket) && q.idle());
        const auto converted=Clock::now();
        const unsigned v=i%4;
        uint32_t pixels[1024],seq=1+id*16+i,nonce=seq+200,receipt[]={seq,~seq,nonce,~nonce};
        for (unsigned j=0;j<1024;++j)
            pixels[j]=triangle(v,j%32,j/32) ? kRcsColor:kRcsPoison;
        assert(checkRcsProof(pixels,receipt,v,seq,nonce,true,false)==RcsCheck::Pending);
        assert(checkRcsProof(pixels,receipt,v,seq,nonce,true,true)==RcsCheck::PixelMatch);
        // An exact 15x scale covers the panel. Windowed frames keep a border.
        const bool window=i%2==0;
        const unsigned zoom=window ? 8:15,left=(W-w*zoom)/2,top=(H-h*zoom)/2;
        for (unsigned y=0;y<H;++y) for (unsigned x=0;x<W;++x)
            image[y*W+x]=(x>=left && x<left+w*zoom && y>=top && y<top+h*zoom)
                ? rgb[((y-top)/zoom)*w+(x-left)/zoom]:0xff233549;
        for (unsigned j=0;j<1024;++j) if (pixels[j]==kRcsColor)
            image[(700+j/32)*W+880+j%32]=pixels[j];
        cpu=image;
        Op ops[16]{};
        const auto prepared=Clock::now();
        for (unsigned n=0;n<16;++n) {
            const unsigned x=772+n*16, y=672;
            const uint32_t color=0xff0000a0u|((seq+n)<<8);
            const bool copy=n%2;
            ops[n]={copy,int(x),int(y),{int(x),int(copy ? 710:y),8,4},copy ? 0u:color};
            for (unsigned dy=0;dy<4;++dy) for (unsigned dx=0;dx<8;++dx)
                cpu[(y+dy)*W+x+dx]=copy ? image[(710+dy)*W+x+dx]:color;
        }
        const auto oracle=Clock::now();
        const auto before=blit.traffic();
        assert(blit.batch(back,ops,16));
        const auto finished=Clock::now();
        assert(image==cpu && blit.active());
        const auto after=blit.traffic();
        assert(after.blits==before.blits+1 && after.packets==before.packets+16);
        ++tl17Expected;
        tl17Packets+=16;
        for (unsigned angle:{90u,270u}) {
            ++generation;
            DesktopQueue::Receipt r{};
            const auto prior=scan;
            assert(desktop.presentCompleted(back,front,angle,generation,{generation,false},&full,1,r)==Result::Held);
            assert(scan==prior);
            assert(desktop.presentCompleted(back,front,angle,generation,{generation-1,true},&full,1,r)==Result::Held);
            assert(scan==prior);
            const auto begin=Clock::now();
            assert(desktop.presentCompleted(back,front,angle,generation,{generation,true},&full,1,r)==Result::Published);
            const auto end=Clock::now();
            for (unsigned a=0;a<W;++a) for (unsigned b=0;b<H;++b)
                gold[guard+a*H+b]=angle==90 ? cpu[(H-1-b)*W+a]:cpu[b*W+W-1-a];
            assert(scan==gold && r.pixels==W*H);
            printf("TL17_FRAME %u %u %lld %u %u %lld %lld %lld %lld %lld %llu %llu\n",
                id,i,static_cast<long long>(pts),angle,unsigned(window),us(start,converted),
                us(converted,prepared),us(prepared,oracle),us(oracle,finished),us(begin,end),
                static_cast<unsigned long long>(after.upload-before.upload),
                static_cast<unsigned long long>(after.download-before.download));
        }
    }
    assert(desktop.close() && q.close());
}
}
void m2_run_desktop()
{
    auto* f=fopen(getenv("TL17_VIDEO_IN"),"rb");
    TiledRenderer blit;
    assert(f && blit.openReady());
    for (unsigned id=0;id<7;++id) clip(f,blit,id);
    assert(fgetc(f)==EOF && !ferror(f) && fclose(f)==0);
    assert(blit.close() && !blit.counts().cpuTiles);
    puts("PASS TL17 112 CPU frames, 112 synthetic RCS overlays, 1792 modeled BLTs, 224 RAM rotations and 448 held presents");
}
