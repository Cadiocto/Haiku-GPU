# SPDX-License-Identifier: MIT
"""Replay CPU-only checks of client vs kernel predictions and trace object roles.
Usage: python3 check-iris-second.py CHECKOUT IRIS44_UNPACKED
No user input from traces is executed. Run only on trusted checkout.
"""
from pathlib import Path
import subprocess as sp, tempfile,sys
repo,logs=map(lambda s: Path(s).resolve(),sys.argv[1:])
src=repo/'experiments/run002/rcs'
def part(s,a,b):
    if s.count(a)!=1: raise ValueError(a)
    return s[s.index(a):s.index(b,s.index(a))]
k=(src/'RcsContext.cpp').read_text()
c=(src/'iris-client.cpp').read_text()
def rows(txt): return [r.split() for r in txt.splitlines()]
for policy in ('storage-renew','cold-renew'):
    for workload in ('draw','texture'):
        for seed in (1,17):
            stem=logs/f'server16-{policy}-{workload}-{seed}'
            jobs=[None]; fine=[None]
            for r in rows(stem.with_suffix('.txt').read_text()):
                if not r: continue
                if r[0]=='XREQ': jobs.append([])
                if r[0]=='XBO':
                    assert int(r[1])==len(jobs[-1])
                    jobs[-1].append(tuple(int(f,0) for f in r[2:6]))
            for r in rows(Path(str(stem)+'-state.txt').read_text()):
                if r and r[0]=='CONTEXT': fine.append(int(r[-1]))
            assert len(jobs)==len(fine)==36
            handles=[]; slots=[]
            for n in range(16):
                w=4+2*n if n else 3
                r=5+2*n
                assert fine[w]==n+1 and fine[r]==n+2
                assert len(jobs[w])==len(jobs[r])==12
                def unique_out(j):
                    out=[i for i,b in enumerate(jobs[j]) if i not in (1,11) and b[3]&4]
                    assert len(out)==1
                    return out[0]
                out=unique_out(w)
                shared=jobs[w][out]
                inp=[i for i,b in enumerate(jobs[r]) if b[:3]==shared[:3] and not b[3]&4]
                assert len(inp)==1
                handles.append(shared[0])
                slots.append((out,inp[0],unique_out(r)))
            resize=[(i*2+4,h) for i,h in enumerate(handles) if i and h!=handles[i-1]]
            assert [i for i,h in resize]==([12,20,28] if workload=='draw' else [])
            assert slots[0]==(7 if workload=='draw' else 5,5,7)
            expected=slots[0] if policy=='cold-renew' else (7 if workload=='draw' else 6,6,8)
            assert all(t==expected for t in slots[1:])
            print(stem.name,'pairs=16 writerOut_readerIn_readerOut=',slots[0],slots[1],'initial=',handles[0],'new=',resize,flush=True)
# Use unmodified CPU predicates from the two source files. A separate
# generator calculates the client pixels with its per-frame rotation.
cpp=r"""
#include <cassert>
#include <cstdint>
#include <cstdio>
namespace rcs_file { struct Binding { const void* storage; unsigned bytes; }; }
bool allZero(const void* ptr,unsigned n) {
  auto p=static_cast<const unsigned char*>(ptr);
  for(unsigned i=0;i<n;++i) if(p[i]) return false;
  return true;
}
""" + part(k,'unsigned y0Index(', '// Mesa 236dab66a3') + part(c,'constexpr int corners[4][2]', '// Keep the render target') + r"""
int main() {
  for(unsigned seed=1;seed<=17;seed+=16)
  for(unsigned tex=0;tex<2;++tex)
  for(unsigned seq=seed;seq<=seed+1;++seq) {
    unsigned width=tex?128:32;
    uint32_t linear[16384]={},tile[16384]={};
    for(unsigned y=0;y<width;++y) for(unsigned x=0;x<width;++x) {
      uint32_t p;
      if(tex) {
        unsigned u=x/4,v=y/4;
        for(unsigned i=0;i<seq%4;++i){auto next=31-u;u=v;v=next;}
        auto fg=layerPixel(seq,1,u,v),bg=layerPixel(seq,0,x/2,y/2);
        unsigned a=fg>>24;
        p=0xff000000u;
        for(unsigned i=0;i<24;i+=8)
          p|=(((bg>>i&255)*(255-a)+(fg>>i&255)*a+127)/255)<<i;
      } else {
        const bool inside=seq%4==1 ? (x<28 && y<28 && x+y>=32)
           : (x>=4 && y<28 && 4*int(y)-4*int(x)+1>0);
        p=inside ? 0xff0000ffu|(seq<<8):0xffff0000u;
      }
      linear[y*width+x]=tile[y0Index(width,x,y)]=p;
    }
    if(!tex) assert(match(reinterpret_cast<uint8_t*>(linear),seq,width,width));
    const auto bytes=4*width*width;
    bool l=sharedPixels({linear,bytes},seq,tex,true);
    bool t=sharedPixels({tile,bytes},seq,tex,false);
    printf("seed=%u texture=%u seq=%u modeled_linear=%u modeled_tiled=%u\n",seed,tex,seq,l,t);
    assert(l==t && l==(seq==seed));
  }
  printf("FIRST_ACCEPTED=4/4 SECOND_REFUSED=4/4 CPU_PREDICATES_ONLY=1 GPU=NOT_RUN\n");
}
"""
with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'check'
    sp.run(['g++','-std=c++17','-Wall','-Werror','-O2','-fsanitize=undefined','-fno-sanitize-recover=all','-x','c++','-o',app,'-'],input=cpp,text=True,check=True)
    sp.run([app],check=True)
