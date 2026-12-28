#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use the single-packet hardware model with the real automatic boot path."""
from pathlib import Path
import runpy
import sys
out = Path(sys.argv[1])
splice = runpy.run_path('tests/run002-m2/model.py')['splice']
source = (out / 'model.cpp').read_text()
# No render service or second route is linked. The simulator answers only
# the read-only module request. Attempting to load the render service fails.
source = splice(source, '#include "NativeRenderService.h"', '#include "CandidateM2Module.h"')
source = splice(source, 'static int32_t runService();', '')
source = source.replace('RENKU_N150_RENDER_SERVICE', 'RENKU_N150_BOOT_M2')
source = splice(source, '*out=&gN150RenderService.info;', '*out=&gN150BootM2.info;')
if sys.argv[2:] == ['1']:
    source = splice(source, '#include "CandidateM2Module.h"',
        '#include "CandidateM2Module.h"\n#include "NativeRenderService.h"')
    source = splice(source, 'if (!strcmp(name,RENKU_N150_BOOT_M2)) {\n        if (scenario16', '''
    if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
        ++references;
        *out=&gN150RenderService.info;
        return B_OK;
    }
    if (!strcmp(name,RENKU_N150_BOOT_M2)) {
        if (scenario16''')
    source = splice(source, 'if (!strcmp(name,RENKU_N150_BOOT_M2)) {\n        assert(__atomic_fetch_sub',
        'if (!strcmp(name,RENKU_N150_BOOT_M2) || !strcmp(name,RENKU_N150_RENDER_SERVICE)) {\n        assert(__atomic_fetch_sub')
source = splice(source, '#include "entry.inc"', '#include "live-entry.inc"')
source = splice(source, '#include "verdict.inc"', '''
    n150_m2_record first{};
    assert(gN150BootM2.snapshot(&first)==B_BUSY);
    const auto rc=panelOpen(&actual,gN150BootExercise.start_once,step,scenario);''')
source = splice(source, 'if (capture12::scenario) {\n\t\tassert(runReport(0)==0);',
                '#include "live-verdict.inc"\n    if (capture12::scenario) {\n\t\tassert(runReport(0)==0);')
(out / 'model.cpp').write_text(source)
# M2 uses one additional read-only ioctl and the same descriptor.
cli = Path('tests/run002-vtd-native/report-host.cpp').read_text()
cli = splice(cli, 'assert(queries==((invalid==5 || invalid==8) ? 5u : 7u));',
             'assert(!invalid && queries==8);')
(out / 'cli-hooks.cpp').write_text(cli)
source = splice(source, 'Case16 scenario16;', 'Case16 scenario16;\nstatic unsigned badJob=0;')
(out / 'model.cpp').write_text(source)
# Corrupt the destination after the emulated BLT, before CPU inspection.
single = Path('tests/run002-m2/single.inc').read_text()
single = splice(single, 'job.retired=true;', '''if (badJob && badJob==job.tag) {
        auto* pixel=job.privateRange(root,d,4,true);
        assert(pixel);
        pixel[0]^=1;
    }
    job.retired=true;''')
(out / 'single.inc').write_text(single)
