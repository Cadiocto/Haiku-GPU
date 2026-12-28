// SPDX-License-Identifier: MIT
#include "Packed2D.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace n150_batch;
bool tl17LoseReply=false;
unsigned tl17Expected=0;

namespace {
constexpr int W=320,H=176,P=W+12,G=16;
using Image=std::vector<uint32_t>;
using List=std::vector<Op>;
Image seed() {
    Image b(G+P*H+G);
    for (size_t i=0;i<b.size();++i) b[i]=0xff000000u|uint32_t(i*13333u&0xffffff);
    return b;
}
Surface canvas(Image& b) {
    return {reinterpret_cast<uint8_t*>(&b[G]),P*H*4,W,H,P*4};
}
Op fill(int x,int y,uint32_t w,uint32_t h,uint32_t c) {
    return {false,x,y,{x,y,w,h},c};
}
Op copy(int x,int y,int sx,int sy,uint32_t w,uint32_t h) {
    return {true,x,y,{sx,sy,w,h},0};
}
// Separate scalar oracle. Iterate only visible destination pixels.
// Always freeze the previous bitmap for copy, even if the grids overlap.
void reference(Image& b,const List& list) {
    for (auto op:list) {
        const auto pre=b;
        for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
            const int64_t dx=int64_t(i)-op.x,dy=int64_t(j)-op.y;
            if (dx<0 || dy<0 || dx>=op.from.width || dy>=op.from.height) continue;
            const auto sx=dx+op.from.x,sy=dy+op.from.y;
            if (sx<0 || sx>=W || sy<0 || sy>=H) continue;
            b[G+j*P+i]=op.copy ? pre[G+sy*P+sx]:op.color;
        }
    }
}
void run(const char* label,const List& ops,unsigned expected,bool packed=true,bool lose=false) {
    auto buf=seed(),ref=buf;
    reference(ref,ops);
    auto q=std::make_unique<Packed2D>();
    TiledRenderer r;
    assert(r.openReady());
    auto s=canvas(buf);
    const auto start=r.traffic();
    tl17LoseReply=lose;
    if (packed) assert(q->draw(r,s,ops.data(),ops.size()));
    else for (auto op:ops) {
        const bool ok=op.copy ? r.copy(s,op.x,op.y,s,op.from):r.fill(s,op.from,op.color);
        assert(ok);
    }
    const auto traffic=r.traffic();
    assert(buf==ref && !tl17LoseReply && r.active()!=lose);
    assert(r.counts().backendFailures==unsigned(lose));
    assert(r.counts().verifiedTiles==expected-unsigned(lose));
    assert(r.counts().cpuTiles==(lose?2u:0u));
    assert(traffic.blits==expected && r.close());
    tl17Expected+=expected;
    using U=unsigned long long;
    printf("TL17 %s ops=%zu BLT=%u controls=%llu upload=%llu download=%llu cpuTiles=%llu exact=1\n",
        label,ops.size(),expected,U(traffic.controls-start.controls),U(traffic.upload),U(traffic.download),
        U(r.counts().cpuTiles));
}
}
void m2_run_desktop() {
    List ui;
    for (int n=0;n<128;++n) ui.push_back(fill(3+n%16*10,4+n/16*6,8,4,0xff225566));
    for (int n=0;n<128;++n)
        ui.push_back(copy(3+n%16*10,100+n/16*6,5+n%16*10,4+n/16*6,8,4));
    run("direct",ui,256,false);
    run("packed",ui,4);
    List tiny;
    for (int n=0;n<65;++n) tiny.push_back(fill(8+n,25,1,1,0xffff1977));
    run("piece-limit",tiny,2);
    run("pixel-limit",{fill(2,1,45,38,1),fill(50,5,50,12,1)},2);
    run("RAW",{copy(8,4,30,7,10,9),copy(71,61,7,3,8,5)},2);
    run("WAR",{copy(8,4,30,7,10,9),copy(31,8,66,100,9,13)},2);
    run("WAW",{copy(8,4,30,7,10,9),copy(9,4,27,19,8,4)},2);
    run("scroll",{copy(5,6,3,4,20,19),copy(100,60,101,63,31,11)},1);
    run("clip",{copy(-3,4,10,10,18,8),copy(311,169,100,20,20,60),copy(170,134,-5,-4,9,10),
        copy(INT32_MIN,4,5,5,6,9),copy(0,0,INT32_MAX,1,UINT32_MAX,UINT32_MAX)},2); // clipped third op reads first destination
    run("colors",{fill(10,8,12,6,1),fill(25,3,8,7,2)},2);
    run("large-scroll",{copy(5,6,3,4,90,42)},4);
    run("lost-reply",{copy(5,6,3,4,20,19),copy(100,60,101,63,31,11),copy(260,5,5,6,20,19)},1,true,true);
    auto q=std::make_unique<Packed2D>();
    auto b=seed();
    TiledRenderer cold;
    const Op bad[]={fill(1,2,3,4,5),{false,3,4,{8,1,1,2},0}};
    assert(!q->draw(cold,canvas(b),bad,2) && b==seed());
    assert(!q->draw(cold,canvas(b),nullptr,1));
    assert(!q->draw(cold,{},bad,1));
    assert(q->draw(cold,canvas(b),nullptr,0));
    uint32_t state=23;
    auto random=[&](unsigned limit) {
        state=state*1664525u+1013904223u;
        return int((state>>8)%limit);
    };
    Image ref=b;
    for (unsigned frame=0;frame<32;++frame) {
        List ops;
        for (int i=0;i<64;++i) {
            const int x=random(W+50)-25,y=random(H+50)-25;
            const auto w=unsigned(random(102)),h=unsigned(random(59));
            if (random(3)==0) ops.push_back(fill(x,y,w,h,0xff444455u+random(4)));
            else {
                const int sx=x+random(27)-13,sy=y+random(29)-14;
                ops.push_back(copy(x,y,sx,sy,w,h));
            }
        }
        reference(ref,ops);
        assert(q->draw(cold,canvas(b),ops.data(),ops.size()) && b==ref);
    }
    assert(!cold.traffic().blits && cold.counts().cpuTiles);
    puts("TL17 PASS CPU-only differential, 32 frames of 64 mixed commands, full output after each frame.");
    puts("TL17 PASS invalid inputs, full buffers, padding and guards. Linux model only.");
}
