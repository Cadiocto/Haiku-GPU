#!/usr/bin/env python3
"""Host-only M1 lifecycle experiment. Never submit the extra BLT."""
from pathlib import Path
import tempfile, subprocess, os, shutil, sys
if not __debug__: raise SystemExit("use normal Python with assertions")
def splice(p,a,b):
    s=p.read_text()
    if s.count(a)!=1: raise ValueError(f'not a unique anchor in {p.name}: {a}')
    p.write_text(s.replace(a,b))
with tempfile.TemporaryDirectory() as work:
    t=Path(work)
    for d in ('tests','headers','src','experiments/run002'):
        shutil.copytree(d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    k=t/'experiments/run002/kernel'
    anchor='#include <KernelExport.h>'
    for fn in ('CandidateBootExercise','NativeCopyController'):
        splice(k/(fn+'.cpp'),anchor,anchor+'\nextern "C" void tl16next(int,const char*);')
    a='if (!fTraceBoot || fDiagnostic.reason) return;'
    splice(k/'NativeCopyController.cpp',a,'tl16next(1,reason);\n    '+a)
    a='const status_t localClose=sOwner->close();'
    splice(k/'CandidateBootExercise.cpp',a,r'''
        if (result.verified==N150_EXEC_BOTH) {
            static uint8_t sample[kBacking]{};
            const BltRequest req{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
                2,3,0,32,0,96,0,uint32_t(kBacking),0xfedcbafe,0};
            tl16next(0,validBltRequest(req) ? "valid":"invalid");
            const auto next=sOwner->prepareBlt(1,req,nullptr,sample);
            tl16next(2,next==JobStatus::Blocked ? "Blocked":next==JobStatus::Busy ? "Busy":
                next==JobStatus::Ready ? "Ready":"Other");
        }
        '''+a)
    p=t/'tests/run002-vtd-native/flow.cpp'
    a='static unsigned resetRounds;'
    splice(p,a,r'''
static bool extraAttempt,extraFinished;
static const char* firstRefusal="none";
static const char* nextStatus="missing";
extern "C" void tl16next(int event,const char* name) {
    if (event==0) { assert(!extraAttempt && !strcmp(name,"valid")); extraAttempt=true; }
    if (event==1 && extraAttempt && !extraFinished && !strcmp(firstRefusal,"none")) firstRefusal=name;
    if (event==2) { assert(extraAttempt && !extraFinished); nextStatus=name; extraFinished=true; }
}
'''+a)
    a='if (getenv("TL14_GT")) {'
    splice(p,a,'''if (getenv("TL16_NEXT")) {
            owner107=true;entryCursor=0x7007;
            for (auto v:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared})
                one(v,SwitchNormal,nullptr,0);
            assert(count==4);
            return 0;
        }
        '''+a)
    a='const bool revoked=transition==RevokeStop || transition==RevokeClock;'
    splice(p,a,r'''if (getenv("TL16_NEXT")) {
            printf("NEXT trial=%u second=%s reason=%s loads=%u masks=%u/%u pte=%u/%u close=%d released=%u\n",
                unsigned(trial),nextStatus,firstRefusal,unsigned(loads),unsigned(ledger.submitted),
                unsigned(ledger.verified),unsigned(ggttSet),unsigned(ggttClear),int(ledger.teardown),unsigned(f.released));
            fflush(stdout);
            assert(extraFinished && !strcmp(nextStatus,"Blocked") && !strcmp(firstRefusal,"stale_grant"));
            assert(ledger.copy==N150_EXEC_JOB_VERIFIED && ledger.fill==N150_EXEC_JOB_VERIFIED);
            assert(rc!=B_OK && ledger.outcome==N150_FAILED && ledger.submitted==3 && ledger.verified==0);
            assert(proof.firstFailure==N150_FAIL_APERTURE_UNAVAILABLE);
            assert(loads==1 && words==4 && ggttSet==7 && ggttClear==7 && f.released && !f.dataLive && !f.slLive);
            assert(ledger.copyResult==N150_EXEC_DATA_PASSED && ledger.fillResult==N150_EXEC_DATA_PASSED);
            assert(publications==1 && copies==1 && fills==1 && !ledger.startup && !ledger.teardown);
            assert(!proof.cleanupStatus && proof.v1.picture==1 && proof.dmaTransition==N150_DMA_RESTORED);
            assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
            assert(!windows::live && panelReturned() && !vaTest::ro && !f.active && f.get<uint64_t>(32)==fw);
            assert(contexts==3 && drains==3 && !f.power && !f.display && !f.oldViews && !f.registerViews);
            assert(stopped && !detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
            assert(guard11::restored());
            // This negative case has its own verdict. The stock verifyReturn
            // expects the unmodified positive exercise, run separately by count.py.
            panelClose(false);
            return true;
        }
        '''+a)
    body=(t/'tests/run002-vtd-native/check.sh').read_text().split('unset TL13_OWNER105')[0]
    body+='build_flow production\nTL16_NEXT=1 TL13_OWNER105=1 "$tmp/flow" >results.log\n'
    env={k:v for k,v in os.environ.items() if not k.startswith('TL')}
    proc=subprocess.run(['bash','-c',body],cwd=t,env=env)
    file=t/'results.log'
    if proc.returncode:
        if file.exists(): print(file.read_text()[-1050:],file=sys.stderr)
        raise SystemExit(proc.returncode)
    lines=[x for x in file.read_text().splitlines() if x.startswith('NEXT ')]
    assert len(lines)==4
    for line in lines: print(line)
    print("PASS negative control. First pair checked. Added prepare refused. Terminal FAILED, APERTURE_UNAVAILABLE. No second submit. Linux model only.")
