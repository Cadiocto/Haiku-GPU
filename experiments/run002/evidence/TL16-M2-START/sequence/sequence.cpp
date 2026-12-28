// SPDX-License-Identifier: MIT
// Differential CPU-only test of the unmodified desktop queue. No open() call.
#include "N150TiledRenderer.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#ifdef NDEBUG
#error Enable assertions
#endif

using namespace n150_render;
namespace {
constexpr int W=1920, H=1200, pitch=4*W+64, pad=64;
using Bytes=std::vector<uint8_t>;
using Ticket=DesktopQueue::Ticket;
using Done=DesktopQueue::CommandReceipt;
struct Sequence {
    DesktopQueue q;
    Bytes actual=Bytes(pad+pitch*H+pad);
    Bytes expected=actual;
    Bytes front=Bytes(pad+4*W*H+pad,0xa7);
    Bytes display=front;
    Bytes dirty=Bytes(W*H);
    Surface canvas{actual.data()+pad,pitch*H,W,H,pitch};
    Surface panel{front.data()+pad,4*W*H,H,W,4*H};
    Ticket current{},stale{};
    unsigned generation=0, angle=0, ordinal=0, commands=0, cancelled=0, frames=0;
    uint64_t written=0, published=0, duplicates=0;

    Sequence() {
        for (size_t i=0;i<actual.size();++i)
            actual[i]=uint8_t(i*193u+(i>>6)*241u+(i>>11));
        expected=actual;
    }

    // Read every input from a frozen copy of the preceding image. Iterate
    // individual pixels, with no row-order, clipping or tile helper shared.
    void edit(bool fill,Rect from,int x,int y,int offset,int stride,uint32_t color) {
        const Surface input{canvas.pixels+offset,canvas.bytes-size_t(offset),W,H-4,uint32_t(stride)};
        assert(input.valid());
        const Bytes before=expected;
        uint64_t pixels=0;
        for (int j=0;j<int(from.height);++j) for (int i=0;i<int(from.width);++i) {
            const int dx=x+i,dy=y+j,sx=from.x+i,sy=from.y+j;
            if (dx<0 || dy<0 || dx>=W || dy>=H) continue;
            if (!fill && (sx<0 || sy<0 || sx>=W || sy>=int(input.height))) continue;
            uint8_t* d=expected.data()+pad+dy*pitch+4*dx;
            if (fill) std::memcpy(d,&color,4);
            else std::memcpy(d,before.data()+pad+offset+sy*stride+4*sx,4);
            ++pixels;
            auto& bit=dirty[dy*W+dx];
            if (bit) ++duplicates;
            bit=1;
        }
        Done done{};
        if (fill) {
            assert(x==from.x && y==from.y);
            assert(q.fill(current,from,color,&done));
        } else assert(q.copy(current,x,y,input,from,255,&done));
        assert(done.ticket.owner==&q && done.ticket.serial==current.serial);
        assert(done.generation==generation && done.ordinal==++ordinal);
        assert(done.work.cpuPixels==pixels && !done.work.verifiedPixels && !done.work.verifiedTiles);
        assert(!done.work.backendFailures && actual==expected);
        ++commands;
        written+=pixels;
    }

    void frame(unsigned k) {
        if (k%12==0) {
            ++generation;
            angle=(generation&1) ? 90 : 270;
            std::fill(dirty.begin(),dirty.end(),1);
        }
        assert(q.begin(canvas,generation,current));
        ordinal=0;
        Done marker{}; marker.ordinal=0x5a5a;
        assert(!q.fill(stale,{0,0,1,1},0,&marker) && marker.ordinal==0x5a5a);
        const int xs[]={-11,W-123,700,888,64,127};
        const int ys[]={-5,236,H-69,897,359,517};
        const int x=xs[k%6],y=ys[k%6];
        const int sx=(k&1)?7:-7,sy=(k&2)?11:-11;
        edit(true,{x,y,131,69},x,y,0,pitch,0x31020304u+0x101007u*k);
        edit(false,{x,y,156,97},x+sx,y+sy,0,pitch,0);
        // Unequal source and destination strides with a non-pixel offset.
        // Source and destination overlap, alternating the direction of drift.
        edit(false,{x+sx,y+sy,139,79},x-9,y+7,1+int(k%3),pitch+((k&1)?8:-8),0);
        edit(false,{x-9,y+7,141,81},x-sx,y-sy,0,pitch,0);
        edit(true,{x+28,y+4,65,33},x+28,y+4,0,pitch,0xff121212u+k);
        assert(q.submit(current));
        assert(!q.copy(current,0,0,canvas,{0,0,2,2}));
        assert(actual==expected && display==front);
        DesktopQueue::Receipt receipt{};
        if (k%7==3 && k!=47) {
            assert(q.cancel(current) && !q.reclaim(current,receipt));
            ++cancelled;
            // Keep the edits in the logical image and damage in the oracle.
        } else {
            const int64_t now=1000+int64_t(k)*20;
            assert(q.present(panel,generation+1,angle,now,20)==Present::Invalid);
            assert(!q.reclaim(current,receipt) && display==front);
            assert(q.present(panel,generation,angle,now,20)==Present::Published);
            assert(!q.reclaim(stale,receipt) && q.reclaim(current,receipt));
            assert(!q.reclaim(current,receipt));
            uint64_t count=0;
            for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
                if (!dirty[j*W+i]) continue;
                dirty[j*W+i]=0;
                const int idx=angle==90 ? i*H+H-1-j : (W-1-i)*H+j;
                std::memcpy(display.data()+pad+idx*4,expected.data()+pad+j*pitch+i*4,4);
                ++count;
            }
            assert(receipt.pixels==count && receipt.generation==generation && receipt.commands==ordinal);
            assert(receipt.ticket.owner==&q && receipt.ticket.serial==current.serial);
            assert(front==display && actual==expected);
            published+=count;
            ++frames;
        }
        stale=current;
    }
};
}
int main() {
    Sequence s;
    for (unsigned k=0;k<48;++k) s.frame(k);
    assert(s.commands==240 && s.frames==41 && s.cancelled==7 && s.duplicates>0);
    assert(s.q.counts().cpuPixels==s.written && !s.q.counts().verifiedPixels);
    assert(!s.q.active() && s.q.close());
    std::printf("PASS host CPU only: commands=%u presented=%u cancelled=%u generations=%u "
        "written=%llu published=%llu verifiedGPU=0\n",s.commands,s.frames,s.cancelled,s.generation,
        (unsigned long long)s.written,(unsigned long long)s.published);
}
