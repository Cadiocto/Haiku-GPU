#!/usr/bin/env python3
"""CPU-buffer and measurement control. Run from exact Live #115 source on Linux."""
from pathlib import Path
import tempfile, subprocess, sys, shutil, os
if not __debug__: raise RuntimeError('Assertions required')
def splice(p,a,b):
    s=p.read_text()
    if s.count(a)!=1: raise ValueError(f'not a unique source anchor: {p}: {a}')
    p.write_text(s.replace(a,b))
with tempfile.TemporaryDirectory() as work:
    t=Path(work)
    for d in ('tests','headers','src','experiments/run002'):
        shutil.copytree(d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    k=t/'experiments/run002/kernel/CandidateBootExercise.cpp'
    m=t/'tests/run002-m2-live'
    a='j.readback=uint64_t(system_time());'
    splice(k,'#include "CandidateM2.h"','#include "CandidateM2.h"\nextern "C" void tl16_pixel(unsigned,uint8_t*,uint8_t*);')
    splice(k,a,'tl16_pixel(i+1,sSurface[0],sSurface[1]);\n        '+a)
    # This experiment changes one byte after the BLT readback. The original
    # per-DMA corruptions are covered separately by the unmodified host test.
    splice(m/'fixture.py','if (badJob && badJob==job.tag) {','if (false) {')
    splice(m/'fixture.py','static unsigned badJob=0;', 'static unsigned badJob=0,whichSurface,whichByte;')
    p=m/'live-entry.inc'
    a='static int runCases(const char*)'
    splice(p,a,r'''extern "C" void tl16_pixel(unsigned step,uint8_t* a,uint8_t* b) {
    // Independent byte-wise reference. The second buffer must keep color X.
    for (unsigned side=0;side<2;++side) {
        uint8_t* buffer=side ? b:a;
        const unsigned offset=side ? 608:288;
        const uint32_t color=!side && step==3 ? 0xff03a8e1u : 0xff932414u;
        for (unsigned p=0;p<8192;++p) {
            uint8_t expected=uint8_t(side ? (19*p+3) : (7*p+1));
            const unsigned relative=p-offset;
            if ((!side || step>=2) && p>=offset && relative/256<22 && relative%256<128)
                expected=uint8_t(color >> ((p%4)*8));
            assert(buffer[p]==expected);
        }
    }
    if (badJob!=step) return;
    const unsigned start=whichSurface ? 608:288;
    const unsigned checks[]={0,start-1,start,start+127,start+128,start+21*256+127,start+21*256+128,8191};
    assert(whichByte<8);
    (whichSurface ? b:a)[checks[whichByte]]^=1;
}
''' + a)
    splice(p,'for (unsigned at=1;at<=3;at++) run(LegacyValid,at);',
           '''for (auto mode:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared})
        for (whichSurface=0;whichSurface<2;++whichSurface)
            for (whichByte=0;whichByte<8;++whichByte)
                for (unsigned at=1;at<=3;at++) run(mode,at);''')
    splice(p,'PASS M2 boot model: 4 sessions, 12 ordered BLTs, one release per session',
           'PASS extra host model, 4 valid + 192 damaged sessions')
    a='assert(proof.firstFailure==N150_FAIL_GPU_DATA_MISMATCH);'
    splice(m/'live-verdict.inc',a, a+r'''
    assert(first.data.attempted==badJob && first.data.proved==badJob);
    assert(first.data.pixels==(whichSurface ? 1u:2u));
    assert(ledger.verified==0 && ledger.outcome==N150_FAILED && ledger.submitted==3);
    printf("TL16_EDGE mode=%u at=%u side=%u byte=%u mask=%u\n",
        unsigned(ringTest::trial),badJob,whichSurface,whichByte,first.data.pixels);
    fflush(stdout);''')
    p=m/'check.sh'
    body=p.read_text().split('python3 -B "$live/capture.py"')[0]
    p.write_text(body)
    with (t/'output').open('wb') as log:
        proc=subprocess.run(['bash','tests/run002-m2-live/check.sh'],cwd=t,stdout=log,stderr=subprocess.STDOUT)
    lines=(t/'output').read_text().splitlines()
    if proc.returncode:
        print('\n'.join(lines[-8:]),file=sys.stderr)
        raise SystemExit(proc.returncode)
    edges={x for x in lines if x.startswith('TL16_EDGE ')}
    assert len(edges)==192
    assert sum(x.startswith('candidate_execution=FAILED ') for x in lines)==192
    assert sum(x.startswith('candidate_execution=HARDWARE_PASSED ') for x in lines)==4
    for side in range(2):
        for i in [1,2,3]:
            rows=[x for x in edges if f'at={i} side={side} ' in x]
            assert len(rows)==32
            print(f'PASS step={i} surface={"AB"[side]} 32/32 mismatches detected, no further LOAD, PTE 7/7, DMA RESTORED')
    print('PASS 4/4 valid + 192/192 invalid. CPU oracle for 2 x 8192 bytes after every modeled operation. No device.')
