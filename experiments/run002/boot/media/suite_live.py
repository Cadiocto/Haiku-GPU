# SPDX-License-Identifier: MIT
"""Same-revision manual tests for the unified desktop profile."""
import base64
from hashlib import sha256
import lzma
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
AV_NAME = 'n150-av-reference.mkv'
AV_PATH = 'data/'+AV_NAME
AV_SHA = 'fe8a4cd486bfa8175441d67442ad3c3573123d3b7fe7addc23494e1653748983'
AV_DRIVER = 'add-ons/kernel/drivers/bin/hda'
AV_ALIAS = 'add-ons/kernel/drivers/dev/audio/hmulti/hda'
AV_ADDON = 'add-ons/media/hmulti_audio.media_addon'
AV_PCM = 'add-ons/media/plugins/raw_decoder'
# Follow the same /bin and /system aliases as the actual boot hook and
# launcher. A working /bin/sh alone cannot run Bash arrays or [[ =~ ]].
COMMANDS = ('/bin/sh', '/bin/bash', '/bin/cp', '/bin/mkdir', '/bin/mv', '/bin/sleep',
            '/system/bin/finddir', '/system/bin/n150-report', '/system/bin/n150-candidate-report',
            '/boot/system/bin/n150_desktop_run', '/boot/system/Tracker',
            '/boot/system/servers/syslog_daemon', '/boot/system/preferences/Screen')
# A byte-for-byte match to a staged package is insufficient if that
# package lacked a manual entry point. Inspect the files from the ISO.
MANUAL = {
    'data/n150-direct/N150Player': (b'--suite-window', b'N150_PLAYER_FRAME ', b'N150_PLAYER_WINDOW ',
        b'--suite-av', b'N150_AV_METRICS ', b'N150_AV_RESULT ', b'N150_AV_ROUTE ', b'n150-av-reference.mkv'),
    'data/n150-va/iris-client': (b'IRIS_FD file=',),
    'data/n150-va/n150-va-direct': (b'N150_VA_OPEN clip=', b'N150_DECODE clip='),
}
REPORT = (b'N150_STATS', b'N150_PACING ', b'N150_SCREEN ', b'N150_COPIES ', b'N150_FRONT ',
          b'RESULTS.tsv', b'mixed.log', b'mixed-kernel.log', b'/boot/home/Desktop/N150-Results.zip')
SOURCES = ('N150SuiteReport.cpp', 'N150SuiteArchive.h', 'N150SuiteStats.h')


def av_clip():
    # Keep seven codec vectors and their BUILD.txt unchanged. Reconstitute
    # a separate, byte-identical clip even on runners without an encoder.
    fixture = Path(__file__).with_name(AV_NAME+'.xz.b64')
    raw = base64.b64decode(b''.join(fixture.read_bytes().splitlines()), validate=True)
    stream = lzma.LZMADecompressor(format=lzma.FORMAT_XZ, memlimit=128 << 20)
    clip = stream.decompress(raw, max_length=4709276)
    if not stream.eof or stream.unused_data or len(clip) != 4709275 or sha256(clip).hexdigest() != AV_SHA:
        raise ValueError('bad private A/V fixture')
    return clip


def verify_av(clip, tree, owners, va):
    va.require(sha256(clip).hexdigest() == AV_SHA and owners.get(AV_PATH) == 'haiku'
               and tree.files.get(AV_PATH) == 0o644, 'private A/V fixture')
    va.require(tree.resolve('/boot/system/'+AV_ALIAS) == AV_DRIVER
               and owners.get(AV_DRIVER) == owners.get(AV_ALIAS) == 'haiku'
               and AV_DRIVER in tree.files, 'private A/V audio driver')
    for plugin in (AV_ADDON, AV_PCM):
        va.require(owners.get(plugin) == 'haiku' and plugin in tree.images,
                   'private A/V audio dependency '+plugin)
    print('N150_AV_ASSET=PASS SHA256='+AV_SHA+' HDA=STOCK HMULTI=STOCK PCM=STOCK OUTPUT=UNMEASURED')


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
    (dest/AV_NAME).write_bytes(av_clip())
    (dest/AV_NAME).chmod(0o644)
    for name, data in payload.items():
        (dest/name).write_bytes(data)
        (dest/name).chmod(0o644)
    for name in SOURCES:
        with (check/name).open('xb') as f:
            f.write(va.regular(APP/name))
    with (check/'Jamfile').open('a') as f:
        f.write('Application '+HELPER+' : N150SuiteReport.cpp : libroot.so [ TargetLibstdc++ ] ;\n')
    print('N150_SUITE_STAGED=1 FILES='+str(len(payload))+' AUTOSTART=0')
    # The desktop minimum selects the mixer and FFmpeg. AVFormatReader
    # advertises S16LE as B_MEDIA_RAW_AUDIO. BMediaTrack still asks the
    # Media Kit plugin manager for a decoder, which requires raw_decoder.
    # Keep these stock additions local to the unified desktop package.
    return ('AddDriversToPackage audio hmulti : hda ;\n'
            'AddFilesToPackage add-ons media : hmulti_audio.media_addon ;\n'
            'AddFilesToPackage add-ons media plugins : raw_decoder ;\n'
            'local n150AV = <tl18-av-file>'+AV_NAME+' ;\n'
            'SEARCH on $(n150AV) = [ FDirName $(HAIKU_TOP) data system data n150-test-files ] ;\n'
            'AddFilesToPackage data : $(n150AV) ;\n'
            'local n150Tests =\n\t'+'\n\t'.join(sorted(payload))+'\n\t;\n'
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
