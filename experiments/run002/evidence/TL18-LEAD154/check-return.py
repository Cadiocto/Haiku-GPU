#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""CPU-only regression for the current pre-TAKE helper in a synthetic console.
The program never creates device mappings. It supplies ordinary arrays and
tests actual gates plus the generated helper, without kernel or GPU access.
"""
from pathlib import Path
import tempfile, subprocess as sp, sys
root=(Path(sys.argv[1] if len(sys.argv)>1 else '.').resolve()/'experiments/run002')
patch=(root/'boot/apply-renku-gop.py').read_text()
start=patch.index('namespace n150_gate {\nstruct PassiveCursor')
end=patch.index('} // namespace n150_gate',start)+1
cpp=r'''
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#define N150_DESKTOP_SESSION 1
#include "N150GateCore.h"
using status_t = int;
constexpr status_t B_OK=0, B_BUSY=-1, B_NOT_ALLOWED=-2, B_BAD_VALUE=-3;
static bool gKernelStartup=false;
static bool are_interrupts_enabled(){return true;}
#define IS_USER_ADDRESS(x) false
static unsigned spans=0;
struct StoreSpan { StoreSpan(){++spans;} };
constexpr unsigned bytes=4800*1920;
constexpr uint64_t base=1ull<<30;
alignas(4096) static uint8_t srcBytes[bytes], dstBytes[bytes];
static struct { uintptr_t frame_buffer; int area=1, width=1200,height=1920,depth=32,bytes_per_pixel=4,bytes_per_row=4800; } sConsole{uintptr_t(dstBytes)};
static struct { uintptr_t frame_buffer; int area=1; uint64_t physical_frame_buffer=base; } sBootInfo{uintptr_t(dstBytes)};
'''
cpp+=patch[start:end]
cpp+=r'''
int main(int argc,char** argv){
    using namespace n150_gate;
    assert(argc==2 && init(base,bytes) && mapped(true,1) && mapped(false,2));
    PassiveCursor cursor{10,1,0,2};
    PassiveFrame q{10,1,1,1,{{0,0,1200,1920}}};
    auto publish=[&](){return publishPassiveFrame(cursor,q,srcBytes,bytes);};
    memset(srcBytes,0x55,bytes);
    assert(publish()==B_OK && spans==1920 && cursor.completed==1 && !memcmp(srcBytes,dstBytes,bytes));
    q.sequence=2;
    memset(srcBytes,0xaa,bytes);
    n150_gate_backing back{};
    back.aperture={base,bytes};back.count=1;back.ranges[0]={64ull<<20,bytes};
    uint64_t token=0;
    assert(acquire(10,11,base,bytes,1,2,&back,&token)==N150_GATE_OK);
    if(!strcmp(argv[1],"confirmed")){assert(confirm(token,&back)==N150_GATE_OK);}
    assert(finish(token)==N150_GATE_OK);
    const auto word=sample();
    assert(word==Generation && !(word&Shared));
    const auto rc=publish();
    assert(rc==B_BUSY && spans==1920 && cursor.completed==1 && dstBytes[0]==0x55);
    printf("HOST_RETURN %s finish=OK generation=%llu shared=0 republish=B_BUSY cursor=1 new_spans=0 panel=MODEL GPU=NOT_RUN\n",argv[1],(unsigned long long)(word>>32));
}
'''
with tempfile.TemporaryDirectory() as work:
    c=Path(work)/'return.cpp'
    exe=Path(work)/'return'
    c.write_text(cpp)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all','-I'+str(root/'boot'),'-I'+str(root/'owner'),str(c),'-o',str(exe)],check=True)
    for mode in ('unconfirmed','confirmed'):
        sp.run([str(exe),mode],check=True)
