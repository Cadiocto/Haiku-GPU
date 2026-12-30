# SPDX-License-Identifier: MIT
"""Same-revision manual tests for the unified desktop profile."""
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT/'app_server'
VIDEO = ROOT/'research/tl18-coordination/video-139'
BASE = 'data/n150-test/'
HELPER = 'n150_suite_report'
# Follow the same /bin and /system aliases as the actual boot hook and
# launcher. A working /bin/sh alone cannot run Bash arrays or [[ =~ ]].
COMMANDS = ('/bin/sh', '/bin/bash', '/bin/cp', '/bin/mkdir', '/bin/mv', '/bin/sleep',
            '/system/bin/finddir', '/system/bin/n150-report', '/system/bin/n150-candidate-report',
            '/boot/system/bin/n150_desktop_run', '/boot/system/Tracker',
            '/boot/system/servers/syslog_daemon', '/boot/system/preferences/Screen')
# A byte-for-byte match to a staged package is insufficient if that
# package lacked a manual entry point. Inspect the files from the ISO.
MANUAL = {
    'data/n150-direct/N150Player': (b'--suite-window', b'N150_PLAYER_FRAME ', b'N150_PLAYER_WINDOW '),
    'data/n150-va/iris-client': (b'IRIS_FD file=',),
    'data/n150-va/n150-va-direct': (b'N150_VA_OPEN clip=', b'N150_DECODE clip='),
}
REPORT = (b'N150_STATS', b'N150_PACING ', b'N150_SCREEN ', b'N150_COPIES ', b'N150_FRONT ',
          b'RESULTS.tsv', b'mixed.log', b'mixed-kernel.log', b'/boot/home/Desktop/N150-Results.zip')
SOURCES = ('N150SuiteReport.cpp', 'N150SuiteArchive.h', 'N150SuiteStats.h')


def files(candidate, va):
    va.require(re.fullmatch('[a-f0-9]{40}', candidate) and candidate != '0'*40, 'suite source')
    with tempfile.TemporaryDirectory() as work:
        folder = Path(work)
        sp.run([sys.executable, '-B', VIDEO/'prepare.py', folder], check=True)
        result = {p.name: va.regular(p) for p in folder.iterdir()}
    va.require(len(result) == 16 and 'run.sh' in result and 'SHA256SUMS' in result
               and all(re.fullmatch('[a-zA-Z0-9.-]+', name) for name in result), 'suite corpus')
    result['N150-Run.sh'] = va.regular(APP/'N150-Run.sh')
    result['BUILD.txt'] = (candidate+'\n'+va.OS_PIN+'\n'+''.join(
        va.sha(result[name])+'  '+name+'\n' for name in sorted(result))).encode()
    return result


def install(root, candidate, check, va):
    payload = files(candidate, va)
    dest = root/'data/system/data/n150-test-files'
    va.require(dest.resolve() == dest and not dest.is_symlink(), 'suite directory')
    dest.mkdir()
    for name, data in payload.items():
        (dest/name).write_bytes(data)
        (dest/name).chmod(0o644)
    for name in SOURCES:
        with (check/name).open('xb') as f:
            f.write(va.regular(APP/name))
    with (check/'Jamfile').open('a') as f:
        f.write('Application '+HELPER+' : N150SuiteReport.cpp : libroot.so [ TargetLibstdc++ ] ;\n')
    print('N150_SUITE_STAGED=1 FILES='+str(len(payload))+' AUTOSTART=0')
    return ('local n150Tests =\n\t'+'\n\t'.join(sorted(payload))+'\n\t;\n'
            'n150Tests = $(n150Tests:G=tl18-test-files) ;\n'
            'SEARCH on $(n150Tests) = [ FDirName $(HAIKU_TOP) data system data n150-test-files ] ;\n'
            'AddFilesToPackage data n150-test : $(n150Tests) '+HELPER+' ;\n')


def verify(received, candidate, tree, va, binaries):
    for path, markers in MANUAL.items():
        member = tree.resolve('/boot/system/'+path)
        va.require(member == path and member in tree.images and tree.files.get(member, 0) & 0o111
                   and all(marker in binaries.get(member, b'') for marker in markers),
                   'missing manual test route '+path)
    for path in COMMANDS:
        member = tree.resolve(path)
        va.require(member in tree.images and tree.files.get(member, 0) & 0o111,
                   'missing or non-executable suite dependency '+path)
    expected = files(candidate, va)
    va.require(set(received) == set(expected) | {HELPER}
               and all(received[name] == value for name, value in expected.items()),
               'missing or stale suite member')
    helper = received[HELPER]
    elf = tree.images.get(BASE+HELPER)
    va.require(elf and elf.soname == '_APP_' and tree.files[BASE+HELPER] == 0o755
               and va.ROOT in elf.needed and set(elf.needed) <= {va.ROOT, va.CPP, va.GCC}
               and all(token in helper for token in REPORT)
               and b'/dev/' not in helper, 'invalid report helper')
    print('N150_SUITE_ISO=PASS FILES='+str(len(received))+' REPORT_SHA256='+va.sha(helper))
