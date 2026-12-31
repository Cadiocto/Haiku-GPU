#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Trusted #150 tree plus #42. Session provider through RAM backing, no device."""
from pathlib import Path
import tempfile
import struct
import subprocess as sp
import sys
import hashlib

repo, traces=map(lambda p:Path(p).resolve(),sys.argv[1:3])
before=sys.argv[3:]==['--baseline']
if not before and sys.argv[3:]:
    raise SystemExit('usage: check-session.py checkout I42 [--baseline]')
tests=repo/'tests/run002-iris'
h=(repo/'experiments/run002/evidence/TL18-LEAD149/check-iris-primary.py').read_text()
exec(h[h.index("def need("):h.index("def segment(")]+h[h.index("def sha("):h.index("cpp = r")]+
     h[h.index("def stream("):h.index("with tempfile.TemporaryDirectory()")])
# Keep all production code unchanged. Copy only the RAM harness initializers
# up to owner.open. Use the actual provider directly, bypassing file ioctls.
op=(tests/'session.inc').read_text()
op=op[op.index('void openClient('):op.index('if (!api) assert(!port.bind')]
init=(tests/'draw-init.inc').read_text()
init=init[init.index('win::use=true;'):init.index('memset(file,0')]
code=(tests/'context.cpp').read_text()
code=code[:code.index('int main()')]+r'''
namespace { namespace ctl {
''' + op.replace('void openClient(', 'void startProvider(')+r'''
}
}}
template<class T> T get() {
    T v{};
    assert(fread(&v,sizeof(v),1,stdin)==1);
    return v;
}
alignas(4096) static uint8_t poolBytes[12<<20];
alignas(4096) static uint8_t picture[262144];
static uint8_t dummy[65536]={1};
int main(int argc,char** argv)
{
    assert(argc==2);
    unsigned limit=unsigned(atoi(argv[1]));
    for (unsigned i=0;i<kRcsGlobalPages;++i) pages[i]={global[i],0x1000000+8192*i};
''' + init + r'''
    win::client=true;
    ctl::startProvider(9,{dummy,sizeof(dummy)});
    const auto* api=ctl::active->provider();
    assert(api && api->ready(api->cookie,9));
    Ticket done{};
    uint32_t sharedHandle=0,sharedSize=0;
    uint64_t sharedVa=0,readerFine=0,writerFine=0;
    for (unsigned seq=1;seq<=limit+1;++seq) {
        const auto ctx=get<uint32_t>(), slot=get<uint32_t>(), count=get<uint32_t>();
        const auto len=get<uint32_t>(), texture=get<uint32_t>(), seed=get<uint32_t>();
        Binding b[12]{};
        assert(count==4 || count==12);
        unsigned cursor=0;
        for (unsigned i=0;i<count;++i) {
            unsigned handle=get<uint32_t>(), bytes=get<uint32_t>(), write=get<uint32_t>();
            uint64_t va=get<uint64_t>();
            assert(bytes && bytes%4096==0 && bytes<=sizeof(poolBytes)-cursor);
            auto* p=poolBytes+cursor;
            cursor+=bytes;
            if (!write) assert(fread(p,bytes,1,stdin)==1);
            else memset(p,0,bytes);
            if (i==1) identifier(p);
            if (seq==3 && i==(texture ? 5u:7u)) {
                assert(write && bytes<=sizeof(picture));
                sharedHandle=handle; sharedSize=bytes; sharedVa=va;
                p=picture;
            }
            if ((seq==5 && i==5) || (seq==6 && handle==sharedHandle)) {
                assert(bool(write)==(seq==6) && handle==sharedHandle && bytes==sharedSize
                    && va==sharedVa && bytes<=sizeof(picture));
                if (!write) for (unsigned j=0;j<bytes;++j) assert(!p[j]);
                p=picture;
            }
            if (seq==5 && i==11) memcpy(p,&readerFine,8);
            if (seq==6 && i==11) memcpy(p,&writerFine,8);
            b[i]={handle,bytes,va,bool(write),p};
        }
        Job job{9,seq,ctx,1,0,len,count,b,slot,seq>=5 ? done.cookie:0};
        Ticket t{},out{};
        ctl::DisplayGuard guard;
        const auto sets=win::sets;
        const auto rejected=ctl::rejected;
        auto event=api->submit(api->cookie,job,t);
        if (seq>limit) {
            assert(event==Event::Refused && !t.cookie && !ctl::paused && win::sets==sets
                && !win::held && !win::bound && owner.releasable());
            assert(ctl::rejected-rejected==(limit==2 ? 1u:0u));
            assert(win::desktop.retiredIris(epoch,done));
            printf("retired=%u first_refused=%u rejection=%s ",limit,seq,
                ctl::rejected==rejected ? "before_lease":"after_loan");
            break;
        }
        if (event!=Event::Queued) fprintf(stderr,"unexpected refusal seq=%u event=%u\n",seq,unsigned(event));
        assert(event==Event::Queued && t.sequence==seq && ctl::paused);
        assert(api->observe(api->cookie,t,0,out)==Event::Pending);
        const unsigned width=texture ? 128:32;
        if (seq==3 || seq==5) {
            auto* dst=reinterpret_cast<uint32_t*>(result[1]);
            for (unsigned y=0;y<width;++y) for (unsigned x=0;x<width;++x)
                dst[seq==5 ? y*width+x:shared_test::tile(width,x,y)]
                    =shared_test::expected(seed,texture,x,y);
            const auto prior=result[1][0];
            win::complete(0,seq);
            result[1][0]=prior;
            result[1+b[seq==5 || !texture ? 7:5].bytes/4096][0]=seq==5 ? 2:1;
        } else win::complete(0,seq);
        assert(api->observe(api->cookie,t,0,out)==Event::Completed && out.cookie==t.cookie
            && out.sequence==seq && out.generation==9 && !ctl::paused && win::sets==win::clears);
        done=out;
        assert(api->observe(api->cookie,t,0,out)==Event::Refused);
        if (seq==1) memcpy(&readerFine,b[3].storage,8);
        if (seq==3) memcpy(&writerFine,b[11].storage,8);
        if (seq==5) {
            assert(readerFine==1 && writerFine==1);
            const auto* dst=static_cast<const uint32_t*>(b[7].storage);
            for (unsigned y=0;y<width;++y) for (unsigned x=0;x<width;++x)
                assert(dst[y*width+x]==shared_test::expected(seed,texture,x,y));
        }
    }
    {
        ctl::DisplayGuard guard;
        assert(api->releaseCompleted(api->cookie,done));
        assert(!api->releaseCompleted(api->cookie,done));
        assert(ctl::ended==limit && ctl::scrubbed==1 && ctl::active->disconnect(epoch,9));
    }
    attached=false;
    assert(win::globals.discard()==B_OK && owner.discard()==B_OK);
    printf("release=1 clears=%u GPU=NOT_RUN\n",win::clears);
}
'''
# Use the original build flags, includes and translation units from check-file.sh.
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    (w/'probe.cpp').write_text(code)
    script=(tests/'check-file.sh').read_text().splitlines()
    script='\n'.join(script[:13]+script[15:18]+script[29:35])
    if script.count('"$t/context.cpp"')!=1 or 'trap ' in script:
        raise ValueError('review fixture commands')
    script=script.replace('"$t/context.cpp"','-I"$t" -Wno-unused-function "$w/probe.cpp"')
    sp.run(['bash','-c','w="$1"\n'+script,tests/'check-file.sh',w],check=True)
    for scene in ('draw','texture'):
        for seed in (1,17):
            tag=f'server16-storage-renew-{scene}-{seed}'
            with tempfile.TemporaryFile() as temp:
                n=stream(traces,tag,scene=='texture',seed,temp)
                temp.seek(0)
                print(tag,'input_hashes='+str(n),end=' ',flush=True)
                sp.run([w/'context','2' if before else '5'],stdin=temp,check=True)
