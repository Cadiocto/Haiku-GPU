#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Counterfactual host-only comparison against the separate-allocation BO profile.
Use only the pinned #149 checkout and Iris #42 fixtures. No input checkout edits.
No changes to command bytes, access checks or write exceptions in positive cases.
Do not install these reference constants. They apply to one recorded layout only.
"""
from pathlib import Path
import tempfile
import shutil
import subprocess as sp
import sys

repo, traces = map(lambda p:Path(p).resolve(),sys.argv[1:])
control=Path(__file__).with_name('check-iris-primary.py').read_text()

def sub(text, a, b, count=1):
    if text.count(a)!=count:
        raise ValueError('unexpected source field '+a)
    return text.replace(a,b)

with tempfile.TemporaryDirectory() as work:
    work=Path(work)
    for name in ('RcsContext.h','RcsSharedData.h','RcsDepthData.h','RcsTriangleData.h',
                 'RcsBlendData.h','RcsContext.cpp','../kernel/NativeRcsProvider.h',
                 '../../../tests/run002-iris/context.cpp','../../../tests/run002-iris/shared.inc'):
        rel=(repo/'experiments/run002/rcs'/name).resolve().relative_to(repo)
        (work/rel).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(repo/rel,work/rel)
    rcs=work/'experiments/run002/rcs'
    data=rcs/'RcsSharedData.h'
    s=data.read_text()
    # Scenario-B constants in an isolated host comparator. Replace only the named
    # surface references, NOT the unrelated draw BO sharing a numeric VA.
    for old,new,count in [
        ('0x7effcf2000ULL,8192,','0x7effcf4000ULL,4096,',2),
        ('0x7effc80000ULL,262144,157,','0x7effcd7000ULL,65536,157,',1),
        ('0x7effc80000ULL,262144,282,','0x7effcd7000ULL,65536,282,',1),
        ('0x7effc40000ULL,262144,','0x7effcd3000ULL,16384,',1),
        ('0x7effce4000ULL,8192,','0x7effcd2000ULL,4096,',1),
        ('0xffcf2000,0x7e','0xffcf4000,0x7e',3),
        ('0xffc80000,0x7e','0xffcd7000,0x7e',2),
        ('0xffc40000,0x7e','0xffcd3000,0x7e',1),
        ('0xffce4000,0x7e','0xffcd2000,0x7e',1)
    ]:
        s=sub(s,old,new,count)
    data.write_text(s)
    ctx=rcs/'RcsContext.cpp'
    ctx.write_text(sub(ctx.read_text(),'reader ? job.objects[5].bytes==262144:',
                       'reader ? job.objects[5].bytes==65536:'))
    negative=r"""
        if(seq==3 || seq==5) {
            assert(pass);
            unsigned bad=0;
            auto reject=[&]() {
                PostSync altered{};
                assert(!primaryWrites(job,altered));
                ++bad;
            };
            const unsigned desc=seq==5 ? 6:(texture ? 6:5);
            const unsigned target=seq==5 || texture ? 5:7;
            const unsigned offset=seq==5 ? 224:160;
            for(unsigned byte:{offset-1,offset,offset+7,offset+8}) {
                data[desc][byte]^=1; reject(); data[desc][byte]^=1;
            }
            data[0][0]^=1; reject(); data[0][0]^=1;
            obj[target].gpuVa+=4096; reject(); obj[target].gpuVa-=4096;
            obj[target].bytes+=4096; reject(); obj[target].bytes-=4096;
            obj[target].writable=!obj[target].writable; reject();
            obj[target].writable=!obj[target].writable;
            if(seq==5) {
                data[target][72]^=1; reject(); data[target][72]^=1;
            }
            PostSync again{};
            assert(primaryWrites(job,again) && bad==(seq==3 ? 8u:9u));
        }
"""
    check=work/'ab.py'
    check.write_text(sub(control,'        auto pass=primaryWrites(job,ps);',
                        '        auto pass=primaryWrites(job,ps);'+negative))
    result=sp.check_output([sys.executable,'-B',check,work,traces,'--storage'],text=True)
    print(result,end='')
    if result.count('independent_primaryWrites=11111'+'0'*30+'\n')!=4:
        raise ValueError('unexpected comparison outcome')
    print('B_ONLY profile_shape_1_to_5=4/4 first_unmatched=6 mutations_refused=68/68')
    print('HOST_COMPARATOR_ONLY=1 INPUTS_UNCHANGED=1 PRODUCTION_CHANGED=0 GPU=NOT_RUN')
