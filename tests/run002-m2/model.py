#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Adapt only the Linux joined fixture. No driver or service source rewriting."""
from pathlib import Path
import sys
out=Path(sys.argv[1])
src=Path('tests/run002-vtd-native')
def splice(s,old,new):
    if s.count(old)!=1:
        raise ValueError(f'not a unique fixture anchor: {old}')
    return s.replace(old,new)
s=(src/'flow.cpp').read_text()
s=splice(s,'#include "mock.h"','''#include "mock.h"
#include "NativeRenderService.h"
#include "probe.h"
Case16 scenario16;
static int32_t runService();
static unsigned references,acquisitions;
[[maybe_unused]] static bool lateProfile=false;
''')
s=splice(s,'assert(!directSessionTest);','''if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
        if (scenario16==Case16::NoService) return B_ENTRY_NOT_FOUND;
        __atomic_add_fetch(&references,1u,__ATOMIC_SEQ_CST);
        *out=&gN150RenderService.info;
        return B_OK;
    }
    if (!strcmp(name,RENKU_N150_BOOT_PROFILE)) {
        ++acquisitions;
        if (scenario16==Case16::NoProfile) return B_ENTRY_NOT_FOUND;
    }
    assert(!directSessionTest);''')
s=splice(s,'if (sessionChange==ReturnId && publications','''if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
        assert(__atomic_fetch_sub(&references,1u,__ATOMIC_SEQ_CST)); return B_OK;
    }
    if (sessionChange==ReturnId && publications''')
s=splice(s,'static void exposeCompletion(const Pair& job)', '''#include "single.inc"
static void exposeCompletion(const Pair& job)''')
s=splice(s,'lrc[7]==208','lrc[7]>=152 && lrc[7]<=992 && !((lrc[7]-152)%56)')
s=splice(s,'++publications==1','++publications==loads')
s=splice(s,'job.complete();\n\texposeCompletion(job);','single(job);\n\texposeCompletion(job);')
s=splice(s,'const auto rc=panelOpen(&actual,gN150BootExercise.start_once,step,scenario);',
         '\n#include "verdict.inc"')
s=splice(s,'int main()', '#include "entry.inc"\nint main(int argc,char** argv)')
s=splice(s,'if (getenv("TL15_CTL")) return ctl15::run();',
         'return runCases(argc>1 ? argv[1]:"");\n    if (getenv("TL15_CTL")) return ctl15::run();')
# The joined M1 fixture deliberately disallows a second publication. Here
# allow a next ordered ELSQ only after the previous visible LOAD was consumed.
# Same-value descriptor rewrites are observed via the actual broker call,
# alongside readback of that register. Never infer a LOAD from a call alone.
s=splice(s,'// A second LOAD, even after the first one was consumed, is forbidden.\n\tassert(!reg(0x22550));',
    '''if (reg(0x22550)) {
        assert(!stopped && !ggttClear && reg(0x22550)==1);
    }''')
s=splice(s,'printf("TL10_RETIRE head=', 'if (publications<=3) printf("TL10_RETIRE head=')
guard=(src/'tl11-submission.inc').read_text()
guard=splice(guard,'assert(!inside && !loads && !publications && !reg(0x22550));',
    'assert(!inside && loads==publications && !reg(0x22550));')
guard=splice(guard,'assert(inside && !publications);','assert(inside && loads==publications);')
guard=splice(guard,'const bool wrote=isLoad ? reg(port)!=0 : reg(port)!=before[(port-kQueueBase)/4];',
    'const bool wrote=isLoad ? reg(port)!=0 : reg(port)==value;')
guard=splice(guard,'guard11::source=&broker;', '''guard11::attempts=0;
    guard11::source=&broker;''')
# Faults are injected on the second request at observable device transitions.
guard=splice(guard,'inside=true;', '''inside=true;
    if (publications==1 && port==ports[4] && scenario16==Case16::BeforeLoad) {
        panelRevoke(2); }''')
guard=splice(guard,'assert(words==4 && !loads); ++loads;', '''assert(words==4*(loads+1)); ++loads;
            if (loads==2 && scenario16==Case16::AfterLoad) panelRevoke(2);''')
s=splice(s,'single(job);\n\texposeCompletion(job);','''single(job);
    exposeCompletion(job);
    // A previous series produced exactly the same CSB hardware tag.
    // Reproduce that receipt, or either stale component, after the new LOAD.
    const unsigned replay=replayMask(scenario16);
    if (replay&1) job.hwsp[0x100/4]=publications-2046;
    if (replay&2) job.evidence[0]=(publications-2046)*0x9e3779b9u;
    if (replay&4) job.evidence[1]=~((publications-2046)*0x9e3779b9u);
#ifndef N150_M2_LIVE
    if (scenario16==Case16::SeriesClose) signalSeriesClose();
#endif
    if (scenario16==Case16::SeriesDuplicate) {
        auto* csb=reinterpret_cast<uint64_t*>(job.hwsp)+kCsbRingOffset/8;
        csb[3]=csb[2]; job.hwsp[kCsbTailOffset/4]=3;
        reg(0x223a0)=3;
    }
    if (publications==2) {
        auto* csb=reinterpret_cast<uint64_t*>(job.hwsp)+kCsbRingOffset/8;
        switch (scenario16) {
            case Case16::NoReceipt: job.hwsp[kCsbTailOffset/4]=0; break;
            case Case16::OldReceipt: csb[2]^=3ULL<<47; break;
            case Case16::Duplicate:
                csb[3]=csb[2]; job.hwsp[kCsbTailOffset/4]=3;
                reg(0x223a0)=3; break;
            case Case16::Clock: f.tick+=90001; break;
            case Case16::LostOwner: panelRevoke(2); break;
            case Case16::BadPixels:
                reinterpret_cast<uint8_t*>(f.data[kDestinationPage])[608]^=1; break;
            default: break;
        }
    }
    if (publications==3 && scenario16==Case16::Restore) {
        ringTest::lateByte=reinterpret_cast<uint8_t*>(job.evidence); }''')
s=splice(s,'void modelPost()\n{','''static volatile uint64_t* pendingLateWord17;
void modelPost()
{
    if (publications && reg(0x223a0)==0xffff0000) {
        if (pendingLateWord17) { *pendingLateWord17^=1; pendingLateWord17=nullptr; }
        reg(0x223a0)=scenario16==Case16::NoCursor ? 2:0; }''')
(out/'tl11-submission.inc').write_text(guard)
(out/'model.cpp').write_text(s)
