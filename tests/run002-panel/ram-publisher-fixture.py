# SPDX-License-Identifier: MIT
"""Compile the staged RAM driver. Adapt VM, team and render service fixtures only."""
from pathlib import Path
import runpy
import sys
t = Path(__file__).parent
d = Path('candidate')
stage = runpy.run_path(sys.argv[1])
stage['stage'](d)
device = (d / 'device.cpp').read_text()
hooks = device[device.index('static status_t\ndevice_open('):]
hooks = hooks[:hooks.index('\n\tswitch (op) {')]
assert 'return ramControl(' in hooks and 'n150_clone(' not in hooks
(d / 'hooks.inc').write_text(hooks + '\n\treturn B_DEV_INVALID_IOCTL;\n}\n')
for name in ['Drivers.h', 'team.h', 'vfs.h', 'image.h']:
    (d / name).write_text('#pragma once\n')

service = len(sys.argv) > 2 and sys.argv[2] == '--service'
setter = stage['once']
if service:
    target = Path('panel.cpp')
    src = target.read_text()
    vm = (t / 'ram-owner.inc').read_text().split('static uint64_t table[512];', 1)[0]
    src = stage['between'](src, 'BRIDGE void handoffDesktop() {', 'BRIDGE int panelOpen(',
                           vm + '\n#include "ram-driver.inc"\n')
    src = setter(src, 'assert(device_open(name,0,&published)==B_OK && starts==1 && !clones);',
                 'assert(device_open(name,0,&published)==B_OK && !starts && !clones); prepareRam();')
    # Keep the existing pre-bind suite as an independent run. The additional
    # driver profile opens in CPU mode. Start and bind are a single ioctl.
    verdict = (t.parent / 'run002-tl18/desktop-verdict.inc').read_text()
    verdict = setter(verdict, 'phase==N150_RENDER_BACKEND_BLOCKED',
                     'phase==N150_RENDER_BACKEND_NOT_STARTED')
    verdict = setter(verdict, 'assert(loads==1 && f.active && !panelReturned() && acquisitions==1);',
                     'assert(!loads && !f.active && !panelReturned() && !acquisitions);')
    verdict = setter(verdict, '\tearlyStop(N150_REBOOT);\n\tearlyStop(N150_POWEROFF);\n\thandoffDesktop();',
                     '\thandoffDesktop();\n\tassert(loads==1 && f.active && !panelReturned() && acquisitions==1);'
                     '\n\tearlyStop(N150_REBOOT);\n\tearlyStop(N150_POWEROFF);')
    verdict = verdict.replace('before clone', 'in the RAM profile')
    Path('desktop-verdict.inc').write_text(verdict)
else:
    target = Path('ram.cpp')
    src = target.read_text()
    fixture = (t / 'ram-owner.inc').read_text().split('int main(', 1)[0]
    src = setter(src, '#include "ram-owner.inc"', fixture + '\n#include "ram-publisher.inc"')
    src = setter(src, '    ++desktopGets;', '''    ++desktopGets;
        if (injection("no-module")) return B_NOT_SUPPORTED;''')
src = setter(src, 'status_t get_area_info(area_id id,area_info* out)',
             '#include "ram-team.inc"\nstatus_t get_area_info(area_id id,area_info* out)')
src = setter(src, '    assert(!team && !spec && !mapping && src==17 && kernel && mode==3);', '''
    if (src==81) {
        assert(!team && !spec && !mapping && kernel && mode==3 && !cloneLive);
        if (injection("clone-error")) return B_NO_MEMORY;
        area_info a{};
        assert(get_area_info(src,&a)==B_OK);
        *p=a.address;
        client=static_cast<uint32*>(*p);
        app={*p,bytes,30,team_get_current_team_id(),fixed(mode)|B_SHARED_AREA,B_FULL_LOCK};
        cloneLive=true;
        return 30;
    }
    assert(!team && !spec && !mapping && src==17 && kernel && mode==3);''')
src = setter(src, '    assert(id==17 && panelLive);', '''    if (id==81) {
        if (injection("revoke-error")) return B_BUSY;
        cloneLive=false;
        return B_OK;
    }
    assert(id==17 && panelLive);''')
src = setter(src, '#include "DisplayPublisher.inc"', '#include "candidate/DisplayPublisher.inc"')
src = setter(src, 'void dprintf(const char*,...) {}', r"""
#include <cstdarg>
#include <string>
static std::vector<std::string> receipts;
void dprintf(const char* fmt,...)
{
    if (strncmp(fmt,"N150_RAM_FRAME ",15)) return;
    char line[300];
    va_list ap;
    va_start(ap,fmt);
    const int n=vsnprintf(line,sizeof line,fmt,ap);
    va_end(ap);
    assert(n>0 && n<int(sizeof line) && line[n-1]=='\n');
    receipts.emplace_back(line);
    printf("%s",line);
}
""")
target.write_text(src)
