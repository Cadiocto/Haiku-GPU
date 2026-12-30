#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the pinned and staged system_shutdown on Linux, with modelled OS calls.

No kernel boot, GPU operations or physical power transition. No edits to the OS
checkout. The separate desktop-verdict fixture exercises the actual service.
"""
import argparse
import hashlib
import os
from pathlib import Path
import runpy
import subprocess
import tempfile

RUN = Path(__file__).resolve().parents[2]/'experiments/run002'
BOOT = RUN/'boot'
SHUTDOWN = 'src/system/kernel/shutdown.cpp'
CONSOLE = 'src/system/kernel/debug/frame_buffer_console.cpp'
PINS = {
    SHUTDOWN: '9450785f453de226370e3d9b1eaa0fa765d8935a2b615656e398de78ac24379c',
    'headers/private/kernel/boot_item.h': 'e226bb872f0451d5d149ae151c7a209b9538be5f62ae11afe7f12783992bfa1e',
    'headers/os/drivers/module.h': '32b1f28cca3dec3f1388aca352d42f1ac9b07add3e0370aee0c693ae61c87454',
    CONSOLE: next(row.split()[0] for row in (BOOT/'renku-gop-inputs.sha256').read_text().splitlines()
                  if row.split()[1] == CONSOLE),
}

KERNEL = r"""
#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using int32=int32_t;
using uint32=uint32_t;
using status_t=int32;
constexpr int B_SYSTEM_TEAM=1;
constexpr status_t B_OK=0, B_BUSY=-1, B_NOT_ALLOWED=-2, B_BAD_DATA=-3, B_WOULD_BLOCK=-4;
extern bool gKernelShutdown;
struct team_info { int32 team; };
status_t get_next_team_info(int32*,team_info*);
status_t kill_team(int32);
status_t arch_cpu_shutdown(bool);
void mock_sync();
int mock_uid();
bool team_current_is_jailed();
status_t snooze(int64_t);
void mock_log(const char*,...) __attribute__((format(printf,1,2)));
#define dprintf mock_log
#define sync mock_sync
#define geteuid mock_uid
"""

MODEL = r"""
#include "kernel.h"
#include "boot_item.h"
#include "module.h"
#include "NativeEarlyStop.h"

status_t system_shutdown(bool);
status_t _user_shutdown(bool);

constexpr status_t cpuReturn=123, denied=-21;
constexpr int32 appServer=77;
bool gKernelShutdown=false;
static n150_early_stop gate;
struct Scenario {
    bool reboot=false, absent=false, root=true, jailed=false, claimOnLookup=false;
    bool noInfo=false, noOps=false, retained=true, closedDuringLookup=false, noReturn=false;
    size_t size=sizeof(gate);
    status_t get=B_OK, stop=B_OK, put=B_OK;
    unsigned drain=0, lookups=0, gets=0, ops=0, sleeps=0, puts=0, logs=0;
    unsigned teams=0, kills=0, syncs=0, shutdowns=0, lateClose=0;
};
static Scenario s;
static unsigned cases;

static void reset(bool reboot,bool active=true)
{
    ++cases;
    gKernelShutdown=false;
    s={};
    s.reboot=reboot;
    gate={1,sizeof(gate),0};
    if (active) assert(gate.claim() && !gate.claim());
}

extern "C" void* get_boot_item(const char* name,size_t* bytes)
{
    assert(!gKernelShutdown && bytes && !strcmp(name,RENKU_EARLY_STOP_ITEM));
    ++s.lookups;
    if (s.absent) return nullptr;
    if (s.claimOnLookup) assert(gate.claim());
    *bytes=s.size;
    return &gate;
}

static status_t stop(int32 operation,...)
{
    assert(!gKernelShutdown && gate.closing() && !gate.claim());
    assert(gate.safe()==s.closedDuringLookup);
    assert(operation==(s.reboot ? N150_REBOOT:N150_POWEROFF));
    assert(s.gets==s.puts+1 && s.ops==s.sleeps);
    if (++s.ops<=s.drain) return B_WOULD_BLOCK;
    if (s.stop==B_OK && !s.noReturn && !s.closedDuringLookup)
        assert(gate.complete() && !gate.complete());
    return s.stop;
}

extern "C" status_t get_module(const char* name,module_info** out)
{
    assert(!gKernelShutdown && !strcmp(name,RENKU_EARLY_SERVICE));
    assert(gate.closing() && !gate.safe() && !gate.claim() && out);
    ++s.gets;
    if (s.closedDuringLookup) assert(gate.complete());
    if (s.get!=B_OK) return s.get;
    static module_info service;
    service={RENKU_EARLY_SERVICE,s.retained ? B_KEEP_LOADED:0u,s.noOps ? nullptr:stop};
    *out=s.noInfo ? nullptr:&service;
    return B_OK;
}

extern "C" status_t put_module(const char* name)
{
    assert(!gKernelShutdown && !strcmp(name,RENKU_EARLY_SERVICE));
    assert(s.get==B_OK && s.gets==s.puts+1);
    ++s.puts;
    return s.put;
}

void mock_log(const char* format,...)
{
    assert(!gKernelShutdown && s.puts==s.logs+1);
    assert(strstr(format,"N150_BEFORE_SHUTDOWN reboot=")==format);
    ++s.logs;
}

status_t snooze(int64_t us)
{
    assert(!gKernelShutdown && us==10000 && s.ops==s.sleeps+1);
    ++s.sleeps;
    return B_OK;
}

status_t get_next_team_info(int32* cookie,team_info* info)
{
    assert(s.reboot && gKernelShutdown && !s.syncs && !s.shutdowns);
    const int32 teams[]={B_SYSTEM_TEAM,appServer,99};
    if (*cookie==3) return denied;
    assert(unsigned(*cookie)==s.teams++);
    info->team=teams[(*cookie)++];
    return B_OK;
}

status_t kill_team(int32 team)
{
    assert(s.reboot && gKernelShutdown && !s.syncs && !s.shutdowns);
    assert(team==(s.kills ? 99:appServer));
    ++s.kills;
    if (team==appServer && !s.absent && !gate.safe()) ++s.lateClose;
    return B_OK;
}

void mock_sync()
{
    assert(gKernelShutdown && !s.syncs && !s.shutdowns);
    assert(s.kills==(s.reboot ? 2u:0u));
    ++s.syncs;
}

int mock_uid() { return s.root ? 0:501; }
bool team_current_is_jailed() { return s.jailed; }
status_t arch_cpu_shutdown(bool reboot)
{
    assert(gKernelShutdown && reboot==s.reboot && s.syncs==1 && !s.shutdowns);
    ++s.shutdowns;
    return cpuReturn;
}

#if PATCHED
static void run(status_t expected,unsigned gets=0,unsigned ops=0,unsigned waits=0)
{
    assert(system_shutdown(s.reboot)==expected);
    assert(s.lookups==1 && s.gets==gets && s.ops==ops && s.sleeps==waits);
    assert(s.puts==(s.get==B_OK ? gets:0) && s.logs==s.puts);
    if (expected==cpuReturn) {
        assert(gKernelShutdown && s.shutdowns==1 && s.syncs==1 && !s.lateClose);
        assert(s.teams==(s.reboot ? 3u:0u) && s.kills==(s.reboot ? 2u:0u));
        assert(s.absent || (gate.safe() && gate.closing() && !gate.claim()));
    } else {
        assert(!gKernelShutdown && !s.teams && !s.kills && !s.syncs && !s.shutdowns);
    }
}
#endif

int main()
{
    for (bool reboot:{false,true}) {
        reset(reboot);
        s.root=false;
        assert(_user_shutdown(reboot)==B_NOT_ALLOWED);
        s.root=true;
        s.jailed=true;
        assert(_user_shutdown(reboot)==B_NOT_ALLOWED);
        assert(!s.lookups && !gKernelShutdown && !gate.closing());
        reset(reboot);
#if !PATCHED
        assert(_user_shutdown(reboot)==cpuReturn);
        assert(gKernelShutdown && s.shutdowns && !s.lookups && !s.ops && !gate.safe());
        assert(s.lateClose==unsigned(reboot));
        printf("BASELINE reboot=%u unsafe_at_cpu_shutdown=1 late_app_server_close=%u\n",
            unsigned(reboot),s.lateClose);
#else
        // A live display needs no launcher and no final VFS close.
        run(cpuReturn,1,1);
        reset(reboot,false); s.absent=true; run(cpuReturn);
        reset(reboot,false); run(cpuReturn);
        assert(!gate.complete());
        reset(reboot,false); s.claimOnLookup=true; run(cpuReturn,1,1);
        reset(reboot); assert(gate.complete()); run(cpuReturn);
        reset(reboot); assert(gate.seal()); run(cpuReturn,1,1);
        reset(reboot); s.size--; run(B_BAD_DATA);
        reset(reboot); ++gate.version; run(B_BAD_DATA);
        reset(reboot); --gate.bytes; run(B_BAD_DATA);
        reset(reboot); gate.state=8; run(B_BUSY);
        reset(reboot); gate.state=n150_early_stop::Returned; run(B_BUSY);
        reset(reboot); s.get=denied; run(denied,1);
        reset(reboot); s.get=denied; s.closedDuringLookup=true; run(cpuReturn,1);
        reset(reboot); s.closedDuringLookup=true; run(cpuReturn,1,1);
        reset(reboot); s.noInfo=true; run(B_BAD_DATA,1);
        reset(reboot); s.noOps=true; run(B_BAD_DATA,1);
        reset(reboot); s.retained=false; run(B_BAD_DATA,1);
        reset(reboot); s.noReturn=true; run(B_BUSY,1,1);
        reset(reboot); s.stop=denied; run(denied,1,1);
        reset(reboot); s.stop=B_BUSY; run(B_BUSY,1,1);
        reset(reboot); s.put=denied; run(B_BUSY,1,1);
        reset(reboot); s.drain=1; run(cpuReturn,1,2,1);
        reset(reboot); s.drain=100; run(cpuReturn,1,101,100);
        reset(reboot); s.drain=101; run(B_WOULD_BLOCK,1,101,100);
        // A later explicit shutdown may observe a completed close, without
        // submitting another STOP. Closing remains sealed across the timeout.
        assert(!gate.safe() && !gate.claim() && gate.complete());
        assert(_user_shutdown(reboot)==cpuReturn && s.ops==101 && s.gets==1);
        assert(gate.safe() && gKernelShutdown && !s.lateClose);
        reset(reboot); s.drain=2; s.stop=denied; run(denied,1,3,2);
        printf("PATCHED reboot=%u active=pre_flag cold=sealed timeout=bounded failures=blocked\n",
            unsigned(reboot));
#endif
    }
    printf("HOST_SHUTDOWN patched=%d scenarios=%u BOOT=NOT_RUN GPU=NOT_RUN\n",PATCHED,cases);
}
"""


def check_headers(tree, source, inc):
    # Compile a separate object with the pinned kernel declarations, without
    # mock headers. Match the Linux x86_64 flags in check-pinned-kernel.sh.
    compiler = os.environ.get('CXX', 'g++')

    def query(option):
        return subprocess.check_output([compiler, option], text=True).strip()

    version, arch = query('-dumpversion'), query('-dumpmachine')
    paths = """../build/config_headers private/system/arch/x86_64 private/system/arch/x86
        private/kernel/boot/platform/efi private/kernel/platform/efi private/kernel/platform/pc
        private/kernel private/kernel/arch/x86/64 private/kernel/arch/x86 private/shared
        private/support private private/system os/arch/x86_64 os/arch/x86 os/drivers os/kernel
        os/support os/storage os os/add-ons/graphics os/add-ons/file_systems os/add-ons/input_server
        os/add-ons/device_manager private/drivers private/kernel/util posix arch/x86_64 arch/x86 ."""
    flags = """-D__GLIBC_PREREQ(x,y)=0 -D__HAIKU__ -U__linux__ -D_KERNEL_MODE -D_KERNEL
        -DHAIKU_TARGET_PLATFORM_HAIKU -nostdinc -std=c++17 -fno-exceptions -fno-rtti
        -Wno-multichar -fno-strict-aliasing -mno-red-zone -fPIC -O2 -Wall -Wextra
        -Wno-unused-parameter -Wframe-larger-than=4096 -Werror""".split()
    search = [str(source/'headers'/p) for p in paths.split()]
    search += [query('-print-file-name=include'), '/usr/include/c++/'+version,
               '/usr/include/'+arch+'/c++/'+version]
    subprocess.run([compiler, *flags, '-I'+str(inc), *['-isystem'+p for p in search],
                    '-c', tree/SHUTDOWN, '-o', tree/'shutdown.o'], check=True)
    symbols = subprocess.check_output(['nm', '-u', tree/'shutdown.o'], text=True).split()
    for symbol in ('get_boot_item', 'get_module', 'put_module', 'gKernelShutdown', 'arch_cpu_shutdown'):
        if symbol not in symbols:
            raise ValueError('missing kernel symbol '+symbol)
    print('HOST_PINNED_HEADERS=PASS kernel_object=shutdown.o TARGET_LINK=NOT_RUN')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('os', type=Path, help='pinned RenkuOS Source checkout')
    parser.add_argument('--pinned-headers', action='store_true',
                        help='also compile against full OS headers with Linux x86_64 GCC')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as name:
        tree = Path(name)
        inc = tree/'headers/private/kernel'
        inc.mkdir(parents=True)
        for src, digest in PINS.items():
            raw = (args.os/src).read_bytes()
            if hashlib.sha256(raw).hexdigest() != digest:
                raise ValueError('pinned source drift: '+src)
            dest = inc/Path(src).name if src.endswith('.h') else tree/src
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(raw)

        pinned = tree/'original.cpp'
        pinned.write_bytes((tree/SHUTDOWN).read_bytes())
        for header in ['N150GateCore.h', 'N150GateKernel.h']:
            (inc/header).write_bytes((BOOT/header).read_bytes())
        console = runpy.run_path(str(BOOT/'apply-renku-gop.py'))['console']
        (tree/CONSOLE).write_text(console((tree/CONSOLE).read_text()))
        runpy.run_path(str(BOOT/'stage-rcs-grant.py'))['stage'](tree)
        runpy.run_path(str(RUN/'media/stage-vcs-grant.py'))['stage'](tree)
        for src in (BOOT/'N150BeforeShutdown.inc', RUN/'kernel/NativeEarlyStop.h'):
            if src.read_bytes() != (inc/src.name).read_bytes():
                raise ValueError('early shutdown stage mismatch')
        if args.pinned_headers:
            check_headers(tree, args.os, inc)
        (inc/'kernel.h').write_text(KERNEL)
        for header in ('syscalls.h', 'team.h', 'OS.h', 'SupportDefs.h'):
            (inc/header).write_text('#include "kernel.h"\n')
        (tree/'model.cpp').write_text(MODEL)
        flags = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                 '-fno-exceptions', '-fno-rtti', '-no-pie', '-I'+str(inc)]
        if os.environ.get('SANITIZE'):
            flags.extend(['-fsanitize='+os.environ['SANITIZE'], '-fno-sanitize-recover=all'])
        for i, src in enumerate((pinned, tree/SHUTDOWN)):
            output = tree/('model'+str(i))
            subprocess.run([*flags, '-DPATCHED='+str(i), src, tree/'model.cpp', '-o', output], check=True)
            subprocess.run([output], check=True, timeout=15)


if __name__ == '__main__':
    main()
