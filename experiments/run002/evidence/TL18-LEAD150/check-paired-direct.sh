#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Paired measurements on host RAM, not an FPS or hardware test.
# Arguments: 92cf352 repository root, 72003e93 N150ScreenDamage.cpp
set -euo pipefail
app=$(realpath -e "${1:?root required}")/experiments/run002/app_server
old=$(realpath -e "${2:?old source required}")
test "$(sha256sum <"$old" | cut -d' ' -f1)" = 566188ee1237773b6218d8ad4562fd65d9e4237eec8c728bde82cf9b76e9d3a4
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
cat > main.cpp <<'CPP'
#include "N150TiledRenderer.h"
#undef RENKU_N150_TILED_RENDERER_H
#define n150_render before
#include "N150TiledRenderer.h"
#undef n150_render
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>
namespace {
constexpr unsigned W=1920,H=1200,N=128,B=W*H*4;
using Clock=std::chrono::steady_clock;
using Samples=std::vector<long long>;
template<class Task> long long timing(Task&& task) {
    const auto t=Clock::now(); task();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-t).count();
}
void compare(unsigned angle,unsigned count) {
    std::vector<uint8_t> in(B+64),a(B+64,0x6a),b=a;
    for(size_t i=0;i<in.size();++i) in[i]=uint8_t(i*13u+(i>>11));
    using O=before::DesktopQueue;
    using C=n150_render::DesktopQueue;
    O old;
    C current;
    before::Rect r[]={{0,0,W,H},{0,127,63,9},{70,127,W-70,9},{0,136,W,H-136}};
    if(count==4) r[0].height=127;
    if(count==2) {r[0].height=600; r[1]={0,600,W,600};}
    n150_render::Rect s[4];
    for(unsigned j=0;j<count;++j) s[j]={r[j].x,r[j].y,r[j].width,r[j].height};
    before::Surface os{in.data()+16,B,W,H,W*4},od{a.data()+16,B,H,W,H*4};
    n150_render::Surface ns{in.data()+16,B,W,H,W*4},nd{b.data()+16,B,H,W,H*4};
    Samples op,np;
    for(unsigned i=0;i<N+8;++i) {
        in[16+4*((i*7919)%(W*H))]^=0x5c;
        O::Receipt u{};
        C::Receipt v{};
        if(i==N/2+8) std::swap(od.pixels,nd.pixels);
        const unsigned gen=i>=N/2+8?2:1;
        auto runOld=[&] {
            auto p=timing([&]{assert(old.presentCompleted(os,od,angle,gen,{gen,true},r,count,u)==O::Transfer::Published);});
            if(i>=8) op.push_back(p);
        };
        auto runNew=[&] {
            auto p=timing([&]{assert(current.presentCompleted(ns,nd,angle,gen,{gen,true},s,count,v)==C::Transfer::Published);});
            if(i>=8) np.push_back(p);
        };
        if(i%2) runOld();
        runNew();
        if(!(i%2)) runOld();
        assert(u.pixels==W*H-(count==4?63:0) && v.pixels==u.pixels);
        assert(a==b);
    }
    assert(old.close() && current.close());
    std::sort(op.begin(),op.end()); std::sort(np.begin(),np.end());
    printf("angle=%u count=%u n=%u p50/p95 before_ns=%lld/%lld candidate_ns=%lld/%lld\n",
       angle,count,N,op[N/2-1],op[(N*95+99)/100-1],np[N/2-1],np[(N*95+99)/100-1]);
}
}
int main() {
    for(auto angle:{90u,270u}) for(auto count:{1u,2u,4u}) compare(angle,count);
    puts("PRESENT_COMPLETED=PASS HOST_RAM=1 GPU=NOT_RUN PANEL=NOT_RUN");
}
CPP
build=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$app" -I"$app/../render")
"${build[@]}" -Dn150_render=before -c "$old" -o old.o
"${build[@]}" -Dn150_render=before -c "$app/N150TiledRenderer.cpp" -o tiles.o
"${build[@]}" main.cpp "$app"/{N150TiledRenderer,N150ScreenDamage}.cpp old.o tiles.o -o fixture
./fixture
