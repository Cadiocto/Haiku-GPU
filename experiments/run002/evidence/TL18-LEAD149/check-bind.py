#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the return values of the #149 clone ioctl and the service callback separately.
Actual DisplayPublisher and owner, synthetic render service and RAM. No real present or hardware.
"""
from pathlib import Path
import subprocess as sp
import tempfile
import sys

repo = Path(sys.argv[1]).resolve()
source = (repo/'tests/run002-panel/check-passive-boot.sh').read_text()
def replace(text, old, new):
    if text.count(old)!=1:
        raise ValueError('fixture drift: '+old)
    return text.replace(old,new)

with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    body = (repo/'tests/run002-panel/passive-fixture.py').read_text()
    fixture = root/'bind-fixture.py'
    body = body[:body.index('    assert(desktopGets==expected')]
    body = replace(body, 'return B_NOT_ALLOWED; // deliberate stop before actual service work',
                   'return B_OK; // synthetic service only')
    body = replace(body, '++desktopStops; return B_BAD_DATA;', '++desktopStops; return B_OK;')
    body = replace(body, '++desktopClones; return B_BAD_DATA;',
                   '++desktopClones; return injection("bind-refused") ? B_BAD_DATA:B_OK;')
    body += r"""
    assert(expected==1 && desktopGets==1 && desktopStarts==1 && desktopPuts==0);
    const char* test=std::getenv("TEST_CASE");
    assert(test);
    fault=test;
    n150_mapping d{};
    auto rc=device_ioctl(a,N150_CLONE_PANEL,&d,sizeof d);
    const bool copyout=injection("copyout");
    assert(clones==1 && desktopClones==unsigned(!copyout));
    assert(cloneLive==!copyout && (rc==B_OK)==!copyout);
    if(!copyout) assert(d.area==30 && d.stride==4800);
    printf("case=%s ioctl=%s clone_live=%d callback=%s\n",test,rc==B_OK?"OK":"ERROR",int(cloneLive),
        copyout?"NONE":(injection("bind-refused")?"REFUSED":"OK"));
    assert(device_free(a)==B_OK && !panelLive && !cloneLive && !refs && !reserved);
    assert(desktopStops==1 && desktopPuts==1);
}
'''
Path(sys.argv[2]).write_text(src)
"""
    fixture.write_text(body)
    script = replace(source, 'repo=$(cd "$(dirname "$0")/../.." && pwd)', 'repo=$1')
    script = replace(script, 'mode=${1:-known-limit}', 'mode=known-limit')
    script = replace(script, 'publisher=${2:-$run/owner/DisplayPublisher.inc}', 'publisher=$run/owner/DisplayPublisher.inc')
    script = replace(script, '"$t/passive-fixture.py"', '"$2"')
    script = script[:script.index('for kind in valid')] + """
for test in bind-ok bind-refused copyout; do
    TEST_CASE=$test ./test known-limit valid
done
"""
    run = root/'bind.sh'
    run.write_text(script)
    sp.run(['bash',run,repo,fixture],check=True)
    print('CLONE_ABI_IS_NOT_ACTIVATION=YES SERVICE=STUB PRESENT=NOT_RUN GPU=NOT_RUN')
