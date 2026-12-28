#!/usr/bin/env python3
"""Replay this pair of GLES calls against a RAM-only Renku file and snapshot fixture."""
from pathlib import Path
import tempfile,subprocess as sp,sys,re
if not __debug__: raise SystemExit('requires assertions')
d=Path(__file__).resolve().parent
src=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else d.parent/'live/h'
def read(bits):
    rows=(d/f'{bits}.txt').read_text().splitlines()
    assert f'XCAP param->value {1<<bits}' in rows and rows[-1]=='XSTOP metadata-only'
    assert any('| iris' in l for l in rows)
    if bits==39: assert 'XCAP aperture->aper_size 134217728' in rows
    names=re.findall(r'^\[\s*\d+\]:\s+(\d+)\s+\(.*?\)\s+(.+?)\s+@ (0x[\da-f]+)',(d/f'{bits}.stderr').read_text(),re.M)
    jobs=[]; cursor=0
    for line in rows:
        k,*t=line.split()
        if k not in ('XREQ','XBO','XPIPE','XFENCE','XEND'):continue
        row=[int(x,0) for x in t]
        if k=='XREQ':
            c,start,n,f,num,ns=row
            assert c and start==0 and n%8==0 and n>0 and 1<=num<=256 and ns==1
            j=dict(flags=f,n=n,b=[],pipes=[],sig=[])
        if k=='XFENCE': j['sig'].append(row)
        if k=='XBO':
            i,h,size,v,flags,*rest=row
            assert not any(rest) and len(j['b'])==i and size%4096==v%4096==0
            nameh,name,namev=names[cursor];cursor+=1
            assert int(nameh)==h and int(namev,16)==v
            j['b'].append((h,size,v,flags,name))
        if k=='XPIPE':
            at,kind,addr,dw1,lo,hi=row
            assert kind==1 and at+24<=n
            j['pipes'].append(addr)
        if k=='XEND':
            assert len(j['b'])==num and len(j['sig'])==1 and j['sig'][0][1]==2
            high=[i for i,(_,sz,v,_,_) in enumerate(j['b']) if (v&((1<<48)-1))+sz>1<<39]
            print(bits,n,num,'BO',sum(b[1]//4096 for b in j['b']),'pages, beyond 39:',high,flush=True)
            assert bool(high)==(bits==48)
            jobs.append(j)
    assert len(names)==cursor and len(jobs)==2 and len({j['sig'][0][0] for j in jobs})==2
    return jobs
r48,r=read(48),read(39)
for a,b in zip(r48,r):
    assert [a[k] for k in ('n','flags','sig')]==[b[k] for k in ('n','flags','sig')]
    assert [z[:2]+z[3:] for z in a['b']]==[z[:2]+z[3:] for z in b['b']]
code=(src/'tests/run002-iris/file.cpp').read_text()
assert code.count('Gem a{4095')==1
code=code[:code.index('Gem a{4095')].replace('*file,*other;', '*file;').replace('areas[8]','areas[64]').replace('i<8;','i<64;').replace('id<8 ','id<64 ')
# Only resize the host fixture arrays. No driver header is changed.
code=code.replace('pageTables[4096],privateInput[512],privateOutput[1024]','pageTables[512*128],privateInput[512*1024],privateOutput[512*64]').replace('0x300000,sizeof(privateOutput)','0x900000,sizeof(privateOutput)')
provider='''
unsigned misses,seen;
uint64_t targets[64];
unsigned nt;
Event submit(void*,const Job& job,Ticket& out) {
    assert(job.context && job.vm && job.count>0 && job.objects);
    assert(renderSpace.snapshot(job,snapshots) && renderSpace.intact());
    uint64_t in=0,w=0;
    for(unsigned i=0;i<job.count;++i){
        auto &b=job.objects[i];
        if(b.writable) w+=b.bytes; else in+=b.bytes;
        assert(renderSpace.writable(b.gpuVa,b.bytes)==b.writable);
        assert(bool(renderSpace.input(b.gpuVa,b.bytes))==!b.writable);
    }
    assert(renderSpace.inputs()==in && renderSpace.outputs()==w);
    misses=0;
    for(unsigned i=0;i<nt;i++) misses+=!renderSpace.writable(targets[i],8);
    printf("RAM n=%u bytes=%u tables=%u RO=%llu RW=%llu uncovered=%u/%u\\n",
       job.count,job.bytes,renderSpace.tables(),(unsigned long long)in/4096,
       (unsigned long long)w/4096,misses,nt);
    ++seen;
    if(misses){assert(renderSpace.cancel()); return Event::Refused;}
    out={job.generation,job.sequence,++submitted};
    assert(renderSpace.bind(out));complete=false;
    return Event::Queued;
}
'''
code=code[:code.index('Event submit(')]+provider+code[code.index('int64_t now='):]
code+='\n'
existing={}
for j,job in enumerate(r):
    for h,size,va,f,name in job['b']:
        if h in existing:
            assert existing[h]==(size,va,f,name)
            continue
        existing[h]=(size,va,f,name)
        code+=f'Gem g{h}{{{size},0,0}};assert(run(Create,g{h})==B_OK);\n'
    assert len(existing)<=64
    init=','.join(f'{{g{h}.handle,0,0,0,{v}ULL,{f},{{}}}}' for h,sz,v,f,name in job['b'])
    code+=f'Object b{j}[]={{'+init+'};\n'
    code+=f'Pair s{j}{{}};assert(run(SyncCreate,s{j})==B_OK);s{j}.flags=2;\n'
    code+=f'ExecBuffer e{j}{{uintptr_t(b{j}),{len(job["b"])},0,{job["n"]},0,0,1,uintptr_t(&s{j}),{job["flags"]},ctx.id,0}};\n'
    assert 0<len(job['pipes'])<=64
    code+=f'nt={len(job["pipes"])};\n'
    for k,target in enumerate(job['pipes']):
        code+=f'targets[{k}]={target}ULL;\n'
    wa,=[i for i,b in enumerate(job['b']) if b[-1]=='workaround']
    v=job['b'][wa][2]
    missing=sum(x==v+128 for x in job['pipes'])
    assert missing and not job['b'][wa][3]&4
    if j:
        code+='assert(run(Exec,e1)==B_BUSY && submitted==1 && seen==2);\n'
        code+='assert(run(Query,receipt)==B_OK && receipt.completed==0); complete=true;\n'
    code+=f'assert(run(Exec,e{j})==B_NOT_SUPPORTED && misses=={missing} && submitted=={j});\n'
    code+=f'b{j}[{wa}].flags|=4;assert(run(Exec,e{j})==B_OK && misses==0 && submitted=={j+1});\n'
code+="""
assert(run(Query,receipt)==B_OK && receipt.submitted==2 && receipt.completed==1);
complete=true;
assert(run(Query,receipt)==B_OK && receipt.submitted==2 && receipt.completed==2);
assert(NativeRcsFile::release(file)==B_OK);
for(auto parea:areas)assert(!parea);
puts("PASS two synthetic receipts, no execution. WA corrected in host test metadata only.");
}
"""
with tempfile.TemporaryDirectory() as w:
    p=Path(w)/'replay.cpp'; p.write_text(code)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O1','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Iexperiments/run002/kernel','-Iexperiments/run002','-Iexperiments/run002/rcs','-Itests/run002-buffer-lab','-Itests/run002-mock',p,'-o',p.with_suffix('')],cwd=src,check=True)
    sp.run([p.with_suffix('')],cwd=w,check=True)
