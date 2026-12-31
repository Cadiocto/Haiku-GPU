#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline check of the actual #149 primaryWrites function on #41 server16 captures.
Run: python3 check-iris-primary.py /path/to/Haiku-GPU /path/to/iris41
A zero exit verifies the KNOWN LIMITS at 06472b28, not hardware acceptance.
Only compile a trusted checkout. All objects are host memory, no GPU access.
"""
import hashlib
from pathlib import Path
import struct
import subprocess as sp
import sys
import tempfile

repo, traces = map(Path, sys.argv[1:3])
storage = sys.argv[3:] == ['--storage']
if sys.argv[3:] and not storage:
    raise SystemExit('optional flag: --storage for the additional CPU comparison')

src = repo / 'experiments/run002'
def need(b, why):
    if not b:
        raise ValueError(why)
def segment(f, start, end):
    text = (repo/f).read_text()
    i = text.index(start)
    return text[i:text.index(end, i)]
def part(name, start, end):
    return segment('experiments/run002/'+name, start, end)
def sha(x):
    return hashlib.sha256(x).hexdigest()

cpp = r'''
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <vector>
#include <algorithm>
#include "RcsSharedData.h"
#include "RcsTriangleData.h"
#include "RcsBlendData.h"
#include "RcsDepthData.h"
namespace n150_copy {
constexpr uint64_t kGpuPage=4096, kVaLimit=1ULL<<39;
namespace rcs_file {
''' + part('kernel/NativeRcsProvider.h','struct Binding {','enum class Event') + r'''
}
''' + part('rcs/RcsContext.h','struct RcsIrisResources {','// This record is internal') + \
part('rcs/RcsContext.cpp','bool fineValue(','\n}\n\nbool RcsIrisContext::stage(') + \
segment('tests/run002-iris/context.cpp','static void identifier(', '// Isolated Mesa') + \
segment('tests/run002-iris/shared.inc','static unsigned tile(', 'static void scene(') + r'''
}
using namespace n150_copy;
template <class T> T get() {
    T v{};
    assert(fread(&v, sizeof(v),1,stdin)==1);
    return v;
}
int main() {
    std::vector<uint8_t> prefix;
    for (unsigned seq=1;seq<=35;seq++) {
        const auto ctx=get<uint32_t>(), slot=get<uint32_t>(), count=get<uint32_t>();
        auto len=get<uint32_t>();
        const auto texture=get<uint32_t>(), seed=get<uint32_t>();
        assert(count>=4 && count<=32);
        std::vector<rcs_file::Binding> obj(count);
        std::vector<std::vector<uint8_t>> data(count);
        for(unsigned i=0;i<count;++i) {
            unsigned h=get<uint32_t>(), size=get<uint32_t>(), write=get<uint32_t>();
            uint64_t va=get<uint64_t>();
            assert(size>0 && size<=(2u<<20));
            auto& d=data[i];
            d.resize(size);
            if(!write) assert(fread(d.data(),size,1,stdin)==1);
            obj[i]={h,size,va,bool(write),d.data()};
        }
        assert(obj[1].writable && obj[1].bytes==4096 && obj[0].bytes>=1704 && len<=obj[0].bytes);
        identifier(data[1].data()); // writable BO is not captured
        if(seq==1) prefix.assign(data[0].begin(),data[0].begin()+420);
        if(seq==5 && len==1288) {
            // Mirror expandReader's byte transform only. No retirement is inferred.
            auto& d=data[0];
            assert(std::all_of(d.begin()+1284,d.end(),[](auto b){return b==0;}));
            memmove(d.data()+420,d.data(),1284);
            memcpy(d.data(),prefix.data(),420);
            len=1704;
            // Deliberately model the writer result for this one reader only.
            // Check the empty no-op input separately in Python before replacement.
            const unsigned width=texture ? 128:32;
            assert(count==12 && !obj[5].writable && obj[5].bytes>=width*width*4);
            for(unsigned y=0;y<width;++y) for(unsigned x=0;x<width;++x) {
                uint32_t v=expected(seed,texture,x,y);
                memcpy(data[5].data()+4*tile(width,x,y),&v,4);
            }
        }
        rcs_file::Job job{1,seq,ctx,1,0,len,count,obj.data(),slot,seq>=5?1u:0u};
        PostSync ps{};
        auto pass=primaryWrites(job,ps);
        printf("%d",int(pass));
        if(seq==3 && !pass) {
            const auto* table=texture?shared_ref::textureWriter:shared_ref::drawWriter;
            assert(count==12);
            unsigned matches=0;
            uint32_t first=0;
            if(!exactInput(obj[0],table[0],shared_ref::lines,false,17,first)) {
                std::vector<uint8_t> ref(table[0].size);
                for(unsigned j=0;j<table[0].count;j++) {
                    const auto& line=shared_ref::lines[table[0].first+j];
                    memcpy(ref.data()+line.offset,line.words,64);
                }
                assert(ref.size()==data[0].size());
                auto off=std::mismatch(ref.begin(),ref.end(),data[0].begin()).first-ref.begin();
                assert(size_t(off)<ref.size());
                fprintf(stderr," batch_first_byte_diff=%zu",size_t(off));
            }
            for(unsigned i=0;i<count;i++) {
                const auto& t=table[i];
                const auto& o=obj[i];
                if(t.va!=o.gpuVa || t.size!=o.bytes || t.write!=o.writable) {
                    fprintf(stderr, " BO[%u]=%u@%#llx(expected=%u@%#llx)",i,o.bytes,
                        (unsigned long long)o.gpuVa,t.size,(unsigned long long)t.va);
                    matches++;
                }
            }
            assert(matches);
        }
    }
    assert(getchar()==EOF);
}
'''

def stream(traces, tag, texture, seed, output):
    jobs=[]
    for line in (traces/(tag+'.txt')).read_text().splitlines():
        p=line.split()
        if not p:
            continue
        if p[0]=='XREQ':
            jobs.append((int(p[1]), int(p[4],0)&63, int(p[5]), int(p[3]), []))
        elif p[0]=='XBO':
            objects=jobs[-1][4]
            need(int(p[1])==len(objects), 'object order')
            objects.append(tuple(int(x,0) for x in p[2:6]))
    need(len(jobs)==35, 'request count')
    groups=(traces/(tag+'-state.txt')).read_text().split('CONTEXT ')
    need(len(groups)==36, 'state count')
    digest_count=0
    for i,group in enumerate(groups[1:]):
        ctx,slot,n,length,objs=jobs[i]
        need(len(objs)==n and len(objs)<=32, 'object count')
        lines=group.splitlines()
        head=lines[0].split()
        need(head[:4]==[str(ctx),'compute' if slot else 'render',str(length),str(n)], 'state job')
        output.write(struct.pack('<6I',ctx,slot,n,length,int(texture),seed))
        primary=lines[1].split()
        need(primary[:2]==['PRIMARY',str(i)], 'primary order')
        ro={}
        for line in lines[2:]:
            p=line.split()
            if p[0]=='READ_ONLY':
                k=int(p[1])
                h,size,va,flags=objs[k]
                need(0<size<=2<<20 and not (flags&4) and k not in ro and
                     tuple(int(x,0) for x in p[2:6])==objs[k],'read-only object')
                buf=bytearray(size)
                ro[k]=(buf,p[6])
            elif p[0]=='LINE':
                off=int(p[1])
                data=bytes.fromhex(p[2])
                need(off%64==0 and 0<=off<=len(buf)-64 and len(data)==64, 'sparse row')
                buf[off:off+64]=data
            else:
                need(p[0]=='SERVER16_METADATA' and i==34,'state record')
        for k,(h,size,va,flags) in enumerate(objs):
            output.write(struct.pack('<IIIQ',h,size,bool(flags&4),va))
            if flags&4:
                continue
            buf,pin=ro[k]
            need(sha(buf)==pin, 'object digest')
            digest_count+=1
            if k==0:
                need(sha(buf[:length])==primary[2], 'primary digest')
            if i==4 and length==1288 and k==5:
                need(not any(buf),'no-op shared input')
            output.write(buf)
    return digest_count

with tempfile.TemporaryDirectory() as work:
    base=Path(work)
    code=base/'primary.cpp'
    exe=base/'primary'
    code.write_text(cpp)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-fsanitize=undefined',
            '-fno-sanitize-recover=all','-I',str(src/'rcs'),str(code),'-o',str(exe)],check=True)
    total=0
    for mode in (('storage-renew',) if storage else ('uncompressed','cold-renew')):
        for scene in ('draw','texture'):
            for seed in (1,17):
                tag=f'server16-{mode}-{scene}-{seed}'
                with tempfile.TemporaryFile() as temp:
                    count=stream(traces,tag,scene=='texture',seed,temp)
                    total+=count
                    temp.seek(0)
                    r=sp.run([exe],stdin=temp,stdout=sp.PIPE,stderr=sp.PIPE,text=True,check=True)
                print(tag, 'RO='+str(count), 'independent_primaryWrites='+r.stdout+r.stderr)
                need(len(r.stdout)==35 and not set(r.stdout)-set('01'), 'validator results')
                if storage:
                    continue
                baseline='11111' if mode=='uncompressed' else '11010'
                need(r.stdout==baseline+'0'*30, 'unexpected #149 primary validation pattern')
    print('RO_HASHES='+str(total),('PRIMARY_HASHES=140' if storage else 'PRIMARY_HASHES=280'),'GPU=NOT_RUN RETIREMENT=NOT_RUN IDENTITY_AND_FIRST_READER_PIXELS=MODEL')
