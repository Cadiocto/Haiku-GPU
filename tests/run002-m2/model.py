#!/usr/bin/env python3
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
''')
s=splice(s,'assert(!directSessionTest);','''if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
        ++references;
        *out=&gN150RenderService.info;
        return B_OK;
    }
    if (!strcmp(name,RENKU_N150_BOOT_PROFILE)) ++acquisitions;
    assert(!directSessionTest);''')
s=splice(s,'if (sessionChange==ReturnId && publications','''if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
        assert(references); --references; return B_OK;
    }
    if (sessionChange==ReturnId && publications''')
s=splice(s,'static void exposeCompletion(const Pair& job)', '''#include "single.inc"
static void exposeCompletion(const Pair& job)''')
s=splice(s,'lrc[7]==208','lrc[7]==152')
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
guard=splice(guard,'assert(words==4 && !loads); ++loads;', 'assert(words==4*(loads+1)); ++loads;')
guard=splice(guard,'assert(source && cookie==source->cookie && !port && attempts<5',
    '''assert(source && cookie==source->cookie && !port && attempts<5''')
guard=splice(guard,'guard11::source=&broker;', '''guard11::attempts=0;
    guard11::source=&broker;''')
(out/'tl11-submission.inc').write_text(guard)
(out/'model.cpp').write_text(s)
