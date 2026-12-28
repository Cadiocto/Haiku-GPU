#!/usr/bin/env python3
"""Check M2 rearm under per-LOAD variation and bad observations, Linux host only."""
import os,sys,subprocess,tempfile,shutil
from pathlib import Path
assert __debug__
def one(s,a,b):
    if s.count(a)!=1: raise ValueError(f'anchor: {a}')
    return s.replace(a,b)
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp)
    for d in ('tests','headers','src','experiments/run002'):
        shutil.copytree(d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    m=t/'tests/run002-m2-live'
    p=m/'live-entry.inc'
    s=one(p.read_text(),'badJob=fault;', 'badJob=0; injection=fault/10; atLoad=fault%10;')
    s=one(s,'for (unsigned at=1;at<=3;at++) run(LegacyValid,at);',
        '''for (auto mode:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared}) {
            run(mode,10);
            for (unsigned kind=2;kind<=15;kind++)
                for (unsigned pos=1;pos<=3;pos++) run(mode,kind*10+pos);
        }''')
    s=one(s,'PASS M2 boot model: 4 sessions, 12 ordered BLTs, one release per session','PASS additional M2 Linux-model cases')
    p.write_text(s)
    p=m/'live-verdict.inc'
    start='assert(gN150BootM2.snapshot(&first)==B_OK);'
    s=one(p.read_text(),start,start+r'''
    printf("TL16SEQ mode=%d injection=%u at=%u loads=%u words=%u verified=%u outcome=%u pte=%u/%u released=%u\n",
        int(ringTest::trial),injection,atLoad,loads,words,unsigned(first.data.verified),unsigned(ledger.outcome),
        ggttSet,ggttClear,unsigned(f.released));
    fflush(stdout);
    if(injection>=2) {
        assert(atLoad && injectedSeq && loads==atLoad && publications==atLoad && words==4*atLoad);
        assert(rc!=B_OK && ledger.outcome==N150_QUARANTINED);
        assert(first.data.verified<atLoad && !ledger.verified && !panelReturned());
        assert(ggttSet==7 && ggttClear==0 && !f.released && f.dataLive && f.slLive && f.active);
        panelClose(true);
        return true;
    }
    for (unsigned i=0;i<3;i++) assert(first.data.jobs[i].tag==i+1);
    ''')
    p.write_text(s)
    p=m/'fixture.py'
    s=p.read_text()+r"""
source=splice(source,'static unsigned badJob=0;', 'static unsigned badJob=0,injection=0,atLoad=0; static bool injectedSeq=false;')
source=splice(source,'exposeCompletion(job);','''exposeCompletion(job);
    if(injection==1) {
        // Use the fixture's accepted alternative tuples *within* one series.
        reg(0x2203c)=publications==2?1u:0u;
        reg(0x22234)=publications==1?0x0801c001u:publications==2?0x18001u:0x8001u;
        reg(0x223a0)=publications==2?2u:0x2002u;
    }
    if(injection>=2 && publications==atLoad) {
        auto* csb=reinterpret_cast<uint64_t*>(job.hwsp)+kCsbRingOffset/8;
        const uint64_t stale=job.tag==1?3:job.tag-1;
        switch(injection) {
            case 2: csb[1]^=(stale^job.tag)<<15; break;
            case 3: csb[2]^=(stale^job.tag)<<47; break;
            case 4: csb[3]=csb[2]; csb[2]=csb[1]; csb[1]=UINT64_MAX; job.hwsp[kCsbTailOffset/4]=3; reg(0x223a0)=3; break;
            case 5: csb[4]=csb[2]; break;
            case 6: reg(0x223a0)=0x102; break;
            case 7: reg(0x22034)-=8; break;
            case 8: reg(0x22030)-=8; break;
            case 9: reg(0x22038)^=4096; break;
            case 10: reg(0x22514)^=32; break;
            case 11: reg(0x22518)=32; break;
            case 12: reg(0x2254c)^=1; break;
            case 13: reg(0x2203c)|=4096; break;
            case 14: reg(0x22030)=reg(0x22034)=208; break;
            case 15: csb[1]&=~1ULL; break;
        }
        injectedSeq=true;
    }''')
(out/'model.cpp').write_text(source)
"""
    p.write_text(s)
    cmd=(m/'check.sh').read_text().split('"$work/flow" 2>&1')[0]+'"$work/flow" >results.log\n'
    cmd=one(cmd,'cd "$(dirname "$0")/../.."','cd .')
    proc=subprocess.run(['bash','-c',cmd],cwd=t,env={k:v for k,v in os.environ.items() if not k.startswith('TL')})
    log=t/'results.log'
    if proc.returncode:
        if log.exists(): print(log.read_text()[-1150:],file=sys.stderr)
        raise SystemExit(proc.returncode)
    lines=[x for x in log.read_text().splitlines() if x.startswith('TL16SEQ ')]
    assert len(lines)==176
    print(*lines,sep='\n')
    print("PASS 8 positive, 168 held after injection, 176 total. Linux model only.")
