// SPDX-License-Identifier: MIT
// Paired ordinary-RAM presentation. No GPU or physical scanout.
#include "N150TiledRenderer.h"
#undef RENKU_N150_TILED_RENDERER_H
#define n150_render before
#include "N150TiledRenderer.h"
#undef n150_render
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>
namespace {
constexpr unsigned W=1920,H=1200,N=64,B=W*H*4;
constexpr int64_t period=16667;
using Clock=std::chrono::steady_clock;
using Samples=std::vector<long long>;
template<class Task> long long timing(Task&& task) {
    const auto t=Clock::now(); task();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-t).count();
}
void print(const char* label,Samples a,Samples b) {
    std::sort(a.begin(),a.end()); std::sort(b.begin(),b.end());
    printf("%s baseline_ns=%lld/%lld candidate_ns=%lld/%lld\n",label,a[N/2-1],a[(N*95+99)/100-1],b[N/2-1],b[(N*95+99)/100-1]);
}
void compare(unsigned angle) {
    std::vector<uint8_t> in(B+64),a(B+64,0x6a),b=a;
    for (size_t i=0;i<in.size();++i) in[i]=uint8_t(i*13u+(i>>11));
    before::ScreenDamage old;
    n150_render::ScreenDamage current;
    before::Surface os{in.data()+16,B,W,H,W*4},od{a.data()+16,B,H,W,H*4};
    n150_render::Surface ns{in.data()+16,B,W,H,W*4},nd{b.data()+16,B,H,W,H*4};
    Samples oa,na,op,np;
    uint64_t expected=0;
    for(unsigned i=0;i<N+4;++i) {
        in[16+4*((i*7919)%(W*H))]^=0x5c;
        const bool full=i<N || i==N+1;
        const bool hole=i==N+1;
        const bool cursorOnly=i==N+2;
        before::Rect oc{63,127,7,9}; n150_render::Rect nc{63,127,7,9};
        const unsigned cx=angle==90?H-1-127:127,cy=angle==90?63:W-1-63;
        const size_t cursorSrc=16+4*(127*W+63),cursorDst=16+4*(size_t(cy)*H+cx);
        const auto oldCursor=b[cursorDst];
        if(hole) in[cursorSrc]^=0x5d;
        if(i==N+3) in[16+4*(W+1)]^=0x39; // clean hole inside bounding box
        const auto cleanAt=16+4*(size_t(angle==90?1:W-2)*H+(angle==90?H-2:1));
        const auto cleanBefore=b[cleanAt];
        const auto runOld=[&] {
            auto t=timing([&] {
                if(cursorOnly) return;
                if(full) assert(old.add({0,0,W,H}));
                else {assert(old.add({0,0,1,1})); assert(old.add({W-1,H-1,1,1}));}
            });
            auto p=timing([&]{assert(old.present(os,od,angle,i*period,period,hole?&oc:nullptr)==before::Present::Published);});
            if(i<N){oa.push_back(t);op.push_back(p);}
        };
        const auto runNew=[&] {
            auto t=timing([&] {
                if(cursorOnly) return;
                if(full) assert(current.add({0,0,W,H}));
                else {assert(current.add({0,0,1,1})); assert(current.add({W-1,H-1,1,1}));}
            });
            auto p=timing([&]{assert(current.present(ns,nd,angle,i*period,period,hole?&nc:nullptr)==n150_render::Present::Published);});
            if(i<N){na.push_back(t);np.push_back(p);}
        };
        if(i%2) runOld();
        runNew();
        if(!(i%2)) runOld();
        expected+=full ? uint64_t(W)*H-(hole?63:0):cursorOnly?63:2;
        assert(old.publishedPixels()==expected && current.publishedPixels()==expected);
        assert(a==b);
        if(hole) assert(b[cursorDst]==oldCursor && b[cursorDst]!=in[cursorSrc]);
        if(cursorOnly) assert(b[cursorDst]==in[cursorSrc]);
        if(i==N+3) assert(b[cleanAt]==cleanBefore && b[cleanAt]!=in[16+4*(W+1)]);
        // Independent inverse pixel oracle after whole frames.
        if(full && !hole) for(unsigned y=0;y<W;++y) for(unsigned x=0;x<H;++x) {
            const unsigned sx=angle==90?y:W-1-y,sy=angle==90?H-1-x:x;
            assert(!memcmp(b.data()+16+4*(size_t(y)*H+x),in.data()+16+4*(size_t(sy)*W+sx),4));
        }
        for(unsigned j=0;j<16;++j) assert(b[j]==0x6a);
        for(size_t j=16+B;j<b.size();++j) assert(b[j]==0x6a);
    }
    printf("angle=%u full_frames=%u sparse_and_cursor=4 matched=%u GPU=NOT_RUN\n",angle,N,N+4);
    print("mark",oa,na); print("present",op,np);
}
}
int main(){compare(90);compare(270);}
