#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Usage: bash check-rotation-routing.sh /path/to/Haiku-GPU-92cf352
# Compile a temporary instrumented copy of the #150 producer for path counts only.
# No device, guest, driver, command submission, scanout or timing.
set -euo pipefail
root=$(realpath -e "${1:?path to Haiku-GPU required}")
app=$root/experiments/run002/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
python3 -B - "$app/N150ScreenDamage.cpp" <<'PY'
from pathlib import Path
import sys
text=Path(sys.argv[1]).read_text()
def once(a,b):
    global text
    if text.count(a)!=1:
        raise ValueError('unexpected source '+a)
    text=text.replace(a,b)
once('namespace n150_render {','namespace n150_render {\nunsigned nMark,nFull,nAdd,nFlush,nDirect,nFence;')
once('bool ScreenDamage::add(Rect r)\n{','bool ScreenDamage::add(Rect r)\n{\n ++nAdd;')
once('memset(data.dirty,0xff,sizeof(data.dirty));','++nMark; memset(data.dirty,0xff,sizeof(data.dirty));')
once('if (data.full()) {','++nFlush; if (data.full()) { ++nFull;')
once('if (separate) {','if (separate) { ++nDirect;')
once('void finishFront()\n{','void finishFront()\n{\n ++nFence;')
Path("instrumented.cpp").write_text(text)
PY
cat > main.cpp <<'CPP'
#include "N150TiledRenderer.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
namespace n150_render {
extern unsigned nMark,nFull,nAdd,nFlush,nDirect,nFence;
}
using namespace n150_render;
using Queue=DesktopQueue;
constexpr unsigned w=1920,h=1200,pixels=w*h,frontPitch=h*4;
constexpr size_t frontBytes=pixels*4;
void one(unsigned angle, unsigned pad) {
    const unsigned pitch=w*4+pad;
    std::vector<uint8_t> in(size_t(pitch)*h+31), out(frontBytes+41), reference(out.size());
    Surface src{in.data()+3,in.size()-3,w,h,pitch},dst{out.data()+11,frontBytes,h,w,frontPitch};
    for(size_t i=0;i<in.size();i++) in[i]=uint8_t(i*123+(i>>13));
    Queue queue;
    auto run=[&](const char* label,std::vector<Rect> rects,unsigned direct,unsigned mark,unsigned full) {
        memset(out.data(),0xa5,out.size());
        reference=out;
        std::vector<uint8_t> seen(pixels);
        size_t n=0;
        for(auto r:rects)
            for(unsigned y=r.y;y<r.y+r.height;y++)
                for(unsigned x=r.x;x<r.x+r.width;x++) {
                    if(seen[y*w+x]) continue;
                    seen[y*w+x]=1;
                    ++n;
                    const unsigned u=angle==90?h-y-1:y, v=angle==90?x:w-1-x;
                    memcpy(reference.data()+11+v*frontPitch+u*4,src.pixels+y*pitch+x*4,4);
                }
        nMark=nFull=nAdd=nFlush=nDirect=nFence=0;
        Queue::Receipt got{};
        assert(queue.presentCompleted(src,dst,angle,1,{1,true},rects.data(),rects.size(),got)==Queue::Transfer::Published);
        assert(got.result==Present::Published && got.pixels==n && got.generation==1);
        assert(nDirect==direct && nAdd==(direct?0:rects.size()) && nFlush==1-direct);
        assert(nMark==mark && nFull==full && nFence==1);
        assert(reference==out);
        if(!pad) printf("angle=%u path=%s rects=%zu direct=%u add=%u bulk=%u flush=%u full=%u pixels=%zu\n",
            angle,label,rects.size(),nDirect,nAdd,nMark,nFlush,nFull,n);
    };
    run("screen",{{0,0,w,h}},1,0,0);
    run("stripes",{{0,0,w,600},{0,600,w,600}},1,0,0);
    run("cursor",{{0,0,w,127},{0,127,63,9},{70,127,w-70,9},{0,136,w,h-136}},1,0,0);
    run("overlap",{{0,0,w,h},{10,20,3,7}},0,1,1);
    run("full-union",{{0,0,w,601},{0,600,w,600}},0,0,1);
    run("one-pixel-hole",{{0,0,w,1199},{0,1198,w-1,2}},0,0,0);
    std::vector<Rect> pieces;
    for(int i=0;i<16;++i) pieces.push_back({i*120,0,120,h});
    run("direct-limit",pieces,1,0,0);
    pieces.pop_back();
    pieces.push_back({1800,0,60,h});
    pieces.push_back({1860,0,60,h});
    run("above-limit",pieces,0,0,1);
    assert(queue.close());
}
int main() {
    for(auto angle:{90u,270u}) for(auto pad:{0u,7u}) one(angle,pad);
    puts("PRESENT_COMPLETED=PASS cases=32 exact_bytes=1 single_fence=1 HOST_RAM=1 GPU=NOT_RUN PANEL=NOT_RUN");
}
CPP
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -I"$app" -I"$root/experiments/run002/render" \
    main.cpp instrumented.cpp "$app/N150TiledRenderer.cpp" -o fixture
./fixture
