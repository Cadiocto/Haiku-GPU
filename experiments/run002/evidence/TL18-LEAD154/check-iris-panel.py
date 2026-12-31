# SPDX-License-Identifier: MIT
"""CPU-only minimum budget check. Usage: python3 check-iris-panel.py CHECKOUT"""
import re, subprocess as sp, tempfile,sys
from pathlib import Path
src=Path(sys.argv[1]).resolve()/'experiments/run002'
arena=(src/'kernel/NativeFrameArena.cpp').read_text()
client=(src/'rcs/iris-client.cpp').read_text()
def single(pattern,source):
    match,=re.findall(pattern,source)
    return tuple(map(int,match))
nt,ni,no=single(r'constexpr unsigned tables=(\d+),inputs=(\d+),outputs=(\d+);',arena)
w,h=single(r'constexpr int width=(\d+),height=(\d+),bytes=width\*height\*4;',client)
# Synthetic one-page command buffer + one RGBA8 input + one output page.
# Only measure the memory check. Nothing is bound or executed.
code=r"""
#include "NativeRcsIrisVm.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
using namespace n150_copy::rcs_file;
constexpr unsigned nt=NT,ni=NI,no=NO,bytes=W*H*4;
static_assert(kGpuPage==4096 && bytes%kGpuPage==0 && bytes>ni*kGpuPage);
constexpr unsigned minimum=bytes/kGpuPage+1;
alignas(4096) uint64_t tables[nt][512],inputs[minimum][512],outputs[no][512];
alignas(4096) uint64_t batch[512],image[bytes/8],result[512];
constexpr DmaRange deny{0,0x1000000};
int main(){
    struct Case { unsigned pages,size; bool accept; };
    const Case trials[]={{ni,(ni-1)*4096,true},{ni,ni*4096,false},
        {ni,bytes,false},{minimum-1,bytes,false},{minimum,bytes,true}};
    for(auto c:trials){
        RcsIrisPool pool{{tables[0],{0x1000000,sizeof(tables)}},
            {inputs[0],{0x2000000,c.pages*kGpuPage}},
            {outputs[0],{0x3000000,sizeof(outputs)}},&deny,1,3};
        Binding bo[]={{1,sizeof(batch),0x3ffff000,false,batch},
            {2,c.size,0x400001000,false,image},
            {3,sizeof(result),kVaLimit-sizeof(result),true,result}};
        Job j{7,1,2,1,0,64,3,bo};
        NativeRcsIrisVm v;
        bool ok=v.snapshot(j,pool);
        assert(ok==c.accept);
        if(ok) assert(v.intact() && v.cancel());
        else assert(!v.image() && !v.root());
        printf("input_pages=%u image_bytes=%u batch=4096 snapshot=%s\n",c.pages,c.size,ok?"yes":"no");
    }
    puts("PASS expected RAM-only VM limits. Synthetic BOs, no panel trace, GPU=NOT_RUN.");
}
"""
with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'probe'
    flags=[f'-D{k}={v}' for k,v in zip(['NT','NI','NO','W','H'],[nt,ni,no,w,h])]
    sp.run(['g++','-std=c++17','-Wall','-Werror','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
            '-I'+str(src/'kernel'),'-I'+str(src),*flags,'-x','c++','-o',app,'-'],input=code,text=True,check=True)
    sp.run([app],check=True)
