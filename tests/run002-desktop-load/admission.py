#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Paired host-only PRE-ioctl delays of CPU work and wall-clock waiting."""
from contextlib import ExitStack
from pathlib import Path
import json
import os
import subprocess
import sys
import report

FRAMES = 192
VERSIONS = ('old','new')
FIELDS = ['pressure','late','added_ns','added_cpu_ns','runqueue_ns','slices','ioctl_cpu_ns',*report.FIELDS,'draw_cpu_ns']


def stage(work):
    preamble = ('#include <stdint.h>\nextern "C" void pauseBeforeExec();\n'
                'extern "C" int64_t admissionClock(int64_t,int64_t);\n')
    for name in ('baseline.cpp','N150FrameClient.cpp'):
        f=work/name
        if name=='baseline.cpp' and not f.exists():
            continue
        text=f.read_text()
        point = ('if (!clips)' if name=='baseline.cpp' else 'if (!clips && !fused)')
        point += ' readback<true>(in,out,cmd,clean);'
        report.require(text.count(point)==1,'ambiguous preparation stage')
        text=preamble+text.replace(point, point+'\n\tpauseBeforeExec();')
        if name!='baseline.cpp':
            clock='const int64_t ready=sampleTime();'
            report.require(text.count(clock)==1,'missing admission clock')
            text=text.replace(clock,'const int64_t ready=admissionClock(start,sampleTime());')
        f.write_text(text)


def collect(work,out,controlled):
    with ExitStack() as stack:
        children,traces={},{}
        for version in VERSIONS:
            child=subprocess.Popen([work/('model-'+version),str(FRAMES),str(controlled)],
                                   stdin=subprocess.PIPE,stdout=subprocess.PIPE)
            stack.callback(child.wait)
            stack.callback(child.kill)
            children[version]=child
            traces[version]=stack.enter_context((out/f'{version}-{controlled}.trace').open('xb'))
        for step in range(2*FRAMES):
            reverse=(step+step//16+controlled)%2
            for name in (VERSIONS[::-1] if reverse else VERSIONS):
                child=children[name]
                child.stdin.write(b'X')
                child.stdin.flush()
                line=child.stdout.readline()
                report.require(line.endswith(b'\n'),'missing frame')
                traces[name].write(line)
        for child in children.values():
            child.stdin.close()
            report.require(child.wait(timeout=15)==0 and not child.stdout.read(),'unexpected output')


def read(path,enable,controlled):
    lines=path.read_text().splitlines()
    report.require(len(lines)==FRAMES*2,'incomplete trace')
    for step,line in enumerate(lines):
        nums=list(map(int,line.split()))
        report.require(len(nums)==len(FIELDS) and min(nums)>=0,'field count or sign')
        r=dict(zip(FIELDS,nums))
        i=step%FRAMES
        if not i:
            prior_late=prior_clear=False
            prior_pixels=0
        pressure=(1 if i%16 in (3,10) else 2 if i%16 in (6,13) else 0) if controlled else 0
        report.require(r['frame']==i and r['angle']==(90 if step<FRAMES else 270)
                       and r['pressure']==pressure and not (r['lose'] or r['fallback']),'frame order')
        report.require((r['added_ns']>=9400000 if pressure else not r['added_ns'])
                       and (r['added_cpu_ns']>=9500000 if pressure==1 else True),'missing load')
        late=r['late']
        repeat=i%16==1
        keep=repeat and not prior_late
        report.require(late in (0,1) and (enable or not late) and not (late and (keep or not i))
                       and (not (pressure and enable) or late)
                       and (not late or r['draw_ns']>=8334000),'wrong admission')
        report.require(r['repeat']==repeat and (r['changed']==0)==repeat
                       and r['changed']<=r['painted']<=1920*1200 and r['painted']>0
                       and r['reused']==(prior_pixels if keep else 0),'coverage')
        accepted=not (late or keep)
        report.require(r['controls']==accepted+(not i) and r['blits']==16*accepted
                       and all((r[k]>0)==accepted for k in ('upload_B','download_B','transfers',
                               'ioctl_ns','ioctl_cpu_ns','deferred_rects','accelerated'))
                       and r['committed_B']==r['download_B']==4*r['accelerated']
                       and r['upload_B']<=r['download_B']<=4*r['painted'],'command or payload')
        clear=accepted and r['download_B']<=3072000
        size=r['upload_B']+r['download_B']
        report.require(r['guard_B']==(18432000-size if clear and prior_clear else 0)
                       and r['cleared_B']==(size if clear else 0),'dirty scratch reused')
        report.require(r['draw_cpu_ns']>=r['ioctl_cpu_ns']+r['added_cpu_ns']
                       and r['draw_ns']>=r['ioctl_ns']+r['added_ns'],'bad timing')
        if not keep:
            prior_clear=clear or late
        prior_pixels=r['accelerated']
        prior_late=late
        r['off_cpu_ns']=max(0,r['draw_ns']-r['draw_cpu_ns'])
        r['other_wait_ns']=max(0,r['off_cpu_ns']-max(0,r['added_ns']-r['added_cpu_ns']))
        r['net_cpu_ns']=r['draw_cpu_ns']-r['added_cpu_ns']
        r['client_cpu_ns']=r['net_cpu_ns']-r['ioctl_cpu_ns']
        r['draw_rotate_ns']=r['draw_ns']+r['rotate_ns']
        yield r


def summary(pairs):
    def ranks(vals):
        vals=sorted(vals)
        return [round(vals[(len(vals)*q+99)//100-1]/1000,1) for q in (50,95,99)]
    result=dict(pairs=len(pairs),faster=sum(a['draw_ns']>b['draw_ns'] for a,b in pairs))
    for j,key in enumerate(VERSIONS):
        rows=[p[j] for p in pairs]
        result[key]=dict(work={k:sum(r[k] for r in rows) for k in
            ('slices','late','blits','controls','painted','accelerated','reused','upload_B','download_B')},
            us={k[:-3]:ranks(r[k] for r in rows) for k in rows[0] if k.endswith('_ns')})
    return result


def main():
    if len(sys.argv)==3:
        if sys.argv[1]=='--stage':
            stage(Path(sys.argv[2]))
            return
        work,out=map(Path,sys.argv[1:])
        cpus=sorted(os.sched_getaffinity(0))[:3]
        report.require(len(cpus)==3,'need 3 host CPUs')
        (out/'affinity.txt').write_text(' '.join(map(str,cpus))+'\n')
        for controlled in (0,1):
            collect(work,out,controlled)
    else:
        out=Path(sys.argv[1])
    result=dict(fields=FIELDS,limit_us=8334,gpu='NOT_RUN',cpus=(out/'affinity.txt').read_text().split())
    for controlled in (0,1):
        a,b=[list(read(out/f'{ver}-{controlled}.trace',ver=='new',controlled)) for ver in VERSIONS]
        pairs=list(zip(a,b))
        report.require(all(all(left[k]==right[k] for k in ('angle','frame','changed','painted','pressure'))
                           for left,right in pairs),'different visible work')
        result['loaded' if controlled else 'control']=summary(pairs)
        if controlled:
            for pressure,name in enumerate(('regular','cpu','sleep')):
                result[name]=summary([p for p in pairs if p[0]['pressure']==pressure])
    print(json.dumps(result,indent=2))


if __name__=='__main__':
    main()
