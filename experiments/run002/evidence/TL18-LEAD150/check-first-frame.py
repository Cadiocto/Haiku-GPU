#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay in a trusted, patched checkout. Retains the historical #149 checker."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

repo, traces = [Path(s).resolve() for s in sys.argv[1:]]
helper = repo / 'experiments/run002/evidence/TL18-LEAD149/check-iris-primary.py'
src = helper.read_text()
def replace(old, new):
    global src
    if src.count(old) != 1:
        raise ValueError('unexpected helper at '+old[:60])
    src = src.replace(old,new)

for scene in ('draw','texture'):
    for seed in (1,17):
        states=[]
        for mode in ('storage-renew','cold-renew'):
            path=traces/f'server16-{mode}-{scene}-{seed}-state.txt'
            states.append(path.read_bytes().split(b'CONTEXT '))
        if states[0][3]!=states[1][3] or states[0][5]==states[1][5]:
            raise ValueError('unexpected cold/normal relationship')

replace('        auto pass=primaryWrites(job,ps);',r'''
        auto pass=primaryWrites(job,ps);
        if(seq==3 || (seq==5 && len==1704)) {
            assert(pass);
            unsigned bad=0;
            auto reject=[&]() {
                PostSync probe{};
                assert(!primaryWrites(job,probe));
                ++bad;
            };
            const unsigned desc=seq==5 || texture ? 6:5;
            const unsigned target=seq==5 || texture ? 5:7;
            const bool separate=obj[target].bytes==(texture?65536u:4096u);
            assert(ps.refs.shared==(seed|(texture?0x100u:0u)|(separate?0x200u:0u)));
            auto field=[&](unsigned offset) {
                for(unsigned pos:{offset-1,offset,offset+7,offset+8}) {
                    data[desc][pos]^=1; reject(); data[desc][pos]^=1;
                }
            };
            auto binding=[&](unsigned index) {
                obj[index].gpuVa+=4096; reject(); obj[index].gpuVa-=4096;
                obj[index].bytes-=4096; reject(); obj[index].bytes+=4096;
                obj[index].writable=!obj[index].writable; reject();
                obj[index].writable=!obj[index].writable;
            };
            data[0][0]^=1; reject(); data[0][0]^=1;
            field(224);
            binding(target);
            if(seq==5) {
                data[target][72]^=1; reject(); data[target][72]^=1;
            } else {
                field(160);
                if(texture) {
                    field(288); binding(7); binding(8);
                    // Valid upload for the other profile, with matching
                    // descriptor, cannot be mixed into this request.
                    auto hold=obj[7];
                    obj[7].gpuVa=separate ? 0x7effc40000ULL:0x7effcd3000ULL;
                    obj[7].bytes=separate ? 262144:16384;
                    std::vector<uint8_t> copy(obj[7].bytes);
                    memcpy(copy.data(),data[7].data(),16384);
                    obj[7].storage=copy.data();
                    memcpy(data[desc].data()+224,&obj[7].gpuVa,8);
                    reject();
                    obj[7]=hold;
                    memcpy(data[desc].data()+224,&obj[7].gpuVa,8);
                }
            }
            PostSync again{};
            assert(primaryWrites(job,again) && again.refs.shared==ps.refs.shared);
            assert(bad==(seq==5 ? 9u:(texture ? 23u:12u)));
            fprintf(stderr," seq%u_refused=%u",seq,bad);
        }
''')
replace("for mode in (('storage-renew',) if storage else ('uncompressed','cold-renew')):",
        "for mode in ('uncompressed','cold-renew','storage-renew'):")
replace("baseline='11111' if mode=='uncompressed' else '11010'",
        "baseline='11110' if mode=='cold-renew' else '11111'")
replace("('PRIMARY_HASHES=140' if storage else 'PRIMARY_HASHES=280')",
        "'PRIMARY_HASHES=420 INDEPENDENT_CALLS=1'")
replace("'unexpected #149 primary validation pattern'","'unexpected proposal validation pattern'")
with tempfile.TemporaryDirectory() as work:
    p=Path(work)/'probe.py'
    p.write_text(src)
    output=sp.check_output([sys.executable,'-B',str(p),repo,traces],text=True)
    print(output,end='')
    if any(output.count(t)!=n for t,n in [('seq3_refused=12',6),('seq3_refused=23',6),
                                           ('seq5_refused=9',8)]):
        raise ValueError('incomplete mutation coverage')
    print('MUTATIONS_REFUSED=282/282 COLD_SAME_WRITER=4/4 COLD_READER_REFUSED=4/4')
