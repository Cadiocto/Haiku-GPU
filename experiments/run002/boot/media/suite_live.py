# SPDX-License-Identifier: MIT
"""Same-revision manual tests for the unified desktop profile."""
import base64
from hashlib import sha256
import lzma
from pathlib import Path
import re
import runpy
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT/'app_server'
VIDEO = ROOT/'research/tl18-coordination/video-139'
BASE = 'data/n150-test/'
HELPER = 'n150_suite_report'
AV_NAME = 'n150-av-reference.mkv'
AV_SHA = 'fe8a4cd486bfa8175441d67442ad3c3573123d3b7fe7addc23494e1653748983'
AV_SPECS = {
    25: (AV_NAME, 4709275, AV_SHA),
    24: ('n150-av-24.mkv', 12782948, '0f3bf2ab0a043a5d313ac66fdfc63d0a4937cf92789f9f40856c8b87323ecc01'),
    30: ('n150-av-30.mkv', 12869154, '59e24e9cab7566fd40192956f3d5f78052334324545fbe3523e73f12d34c3b03'),
    60: ('n150-av-60.mkv', 13109235, '15436bddb401df4aeb083b9fcf051cc0592a4d2dea7f01b62feb1d1e4f0a11d9'),
}
AV_ASSETS = {'data/'+name: (size, digest) for name, size, digest in AV_SPECS.values()}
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
        b'--suite-av', b'N150_AV_METRICS ', b'N150_AV_RESULT ', b'N150_AV_ROUTE ', b'n150-av-reference.mkv',
        b'--suite-av24', b'n150-av-24.mkv', b'--suite-av30', b'--suite-av60', b'N150_AV_MINUTE ', b'n150-av-30.mkv', b'n150-av-60.mkv'),
    'data/n150-va/iris-client': (b'IRIS_FD file=', b'--blend-iris', b'--depth-iris',
                                   b'N150_WINDOW_OUTPUT', b'FAIL picture transport'),
    'data/n150-va/n150-va-direct': (b'N150_VA_OPEN clip=', b'N150_DECODE clip='),
}
REPORT = (b'N150_STATS', b'N150_PACING ', b'N150_SCREEN ', b'N150_COPIES ', b'N150_FRONT ',
          b'pbo-begin', b'pbo-pair', b'pbo-both', b'depth.log', b'present.log',
          b'RESULTS.tsv', b'mixed.log', b'mixed-kernel.log', b'/boot/home/Desktop/N150-Results.zip')
SOURCES = ('N150SuiteReport.cpp', 'N150SuiteArchive.h', 'N150SuiteStats.h')
CAPTURE = ROOT/'kernel/live-capture-bcs0.sh'
BOOTSCRIPT = Path('data/config/boot/UserBootscript')
CMP_PACKAGE = 'diffutils-3.12-1-x86_64.hpkg'
CMP_PACKAGE_SHA = 'e3e3334674c4e88fc59b062a03166a02666ab04c7283fd3bee30d533e99b4715'
CMP_SHA = 'cf6e5ac3a12ffdcf258535bd01460170edd14e582298e39b6793913f433dd041'
RAM_PANEL = 'add-ons/kernel/drivers/bin/intel_extreme_n150_candidate'
RAM_PANEL_LINK = 'add-ons/kernel/drivers/dev/graphics/intel_extreme_n150_candidate'
RAM_PROGRAMS = {
    'servers/app_server': (b'n150.tl18.panel', b'application/x-vnd.RenkuOS-N150Panel'),
    'bin/n150_desktop_run': (b'--start-desktop', b'--stop-desktop', b'--retained-active', b'--retained-returned'),
    RAM_PANEL:
        (b'N150_RAM_FRAME ', b'N150 app_server RAM', b'ram_clone', b'ram_start', b'ram_bind', b'ram_stop', b'ram_resume'),
}
RAM_REPORT = (b'activate.log', b'restore.log', b'returnview.log', b'keepactive.log', b'keepback.log')


def ram_pair():
    # Use the same input/output pins as the native staging and host replay.
    stage = runpy.run_path(str(APP/'stage-ram-suite.py'))['stage']
    with tempfile.TemporaryDirectory() as work:
        folder = Path(work)/'pair'
        # Library lookups are part of machine-readable guest/package validation.
        # The standalone stage command still emits its two checksum lines.
        stage(folder, report=False)
        return {p.name: p.read_bytes() for p in folder.iterdir()}


def capture(ram=False):
    return ram_pair()['live-capture-bcs0.sh'] if ram else CAPTURE.read_bytes()


def ram_boot(root, va, pair):
    path = root/BOOTSCRIPT
    old = va.regular(path)
    prefix, marker, tail = old.partition(b'# CP37D_BCS0_CAPTURE_BEGIN')
    va.require(va.sha(prefix) == va.closure.INPUTS[va.closure.BOOTSCRIPT]
               and marker + tail == capture().rstrip()+b'\n'
               and old.count(marker) == 1, 'unexpected RAM boot input')
    return path, prefix+pair['live-capture-bcs0.sh'].rstrip()+b'\n'


def ram_files(candidate, va, pair):
    va.require(set(pair) == {'live-capture-bcs0.sh','N150-Run.sh'}, 'incomplete RAM pair')
    with tempfile.TemporaryDirectory() as work:
        launch = Path(work)/'N150-Run.sh'
        launch.write_bytes(pair['N150-Run.sh'])
        return files_for_launcher(candidate, va, launch)



def av_clip(fps=25):
    # Keep seven codec vectors and their BUILD.txt unchanged. Reconstitute
    # a separate, byte-identical clip even on runners without an encoder.
    name, size, digest = AV_SPECS[fps]
    fixture = Path(__file__).with_name(name+'.xz.b64')
    raw = base64.b64decode(b''.join(fixture.read_bytes().splitlines()), validate=True)
    stream = lzma.LZMADecompressor(format=lzma.FORMAT_XZ, memlimit=128 << 20)
    clip = stream.decompress(raw, max_length=size+1)
    if not stream.eof or stream.unused_data or len(clip) != size or sha256(clip).hexdigest() != digest:
        raise ValueError('bad private A/V fixture')
    return clip


def verify_av(assets, tree, owners, va):
    va.require(assets == AV_ASSETS, 'missing or stale private A/V fixture')
    for path in AV_ASSETS:
        va.require(owners.get(path) == 'haiku' and tree.files.get(path) == 0o644,
                   'private A/V fixture '+path)
    va.require(tree.resolve('/boot/system/'+AV_ALIAS) == AV_DRIVER
               and owners.get(AV_DRIVER) == owners.get(AV_ALIAS) == 'haiku'
               and AV_DRIVER in tree.files, 'private A/V audio driver')
    for plugin in (AV_ADDON, AV_PCM):
        va.require(owners.get(plugin) == 'haiku' and plugin in tree.images,
                   'private A/V audio dependency '+plugin)
    for fps, (name, _, digest) in AV_SPECS.items():
        print(f'N150_AV_ASSET=PASS FPS={fps} SHA256={digest} HDA=STOCK HMULTI=STOCK PCM=STOCK OUTPUT=UNMEASURED')


def files(candidate, va, ram=False):
    if ram:
        return ram_files(candidate, va, ram_pair())
    return files_for_launcher(candidate, va, APP/'N150-Run.sh')


def files_for_launcher(candidate, va, launcher):
    va.require(re.fullmatch('[a-f0-9]{40}', candidate) and candidate != '0'*40, 'suite source')
    with tempfile.TemporaryDirectory() as work:
        folder = Path(work)
        sp.run([sys.executable, '-B', VIDEO/'prepare.py', folder], check=True)
        result = {p.name: va.regular(p) for p in folder.iterdir()}
    va.require(len(result) == 16 and 'run.sh' in result and 'SHA256SUMS' in result
               and all(re.fullmatch('[a-zA-Z0-9.-]+', name) for name in result), 'suite corpus')
    result['N150-Run.sh'] = va.regular(launcher)
    result['BUILD.txt'] = (candidate+'\n'+va.OS_PIN+'\n'+''.join(
        va.sha(result[name])+'  '+name+'\n' for name in sorted(result))).encode()
    return result


def install_report(check, va):
    for name in SOURCES:
        with (check/name).open('xb') as f:
            f.write(va.regular(APP/name))
    with (check/'Jamfile').open('a') as f:
        f.write('Application '+HELPER+' : N150SuiteReport.cpp : libroot.so [ TargetLibstdc++ ] ;\n')


def install(root, candidate, check, va, ram=False):
    # The boot script and launcher are selected together. Never allow a
    # previous capture tail to be silently combined with RAM data.
    if ram:
        pair = ram_pair()
        boot, body = ram_boot(root, va, pair)
        payload = ram_files(candidate, va, pair)
    else:
        payload = files(candidate, va)
    dest = root/'data/system/data/n150-test-files'
    va.require(dest.resolve() == dest and not dest.is_symlink(), 'suite directory')
    dest.mkdir()
    for fps, (name, _, _) in AV_SPECS.items():
        (dest/name).write_bytes(av_clip(fps))
        (dest/name).chmod(0o644)
    for name, data in payload.items():
        (dest/name).write_bytes(data)
        (dest/name).chmod(0o644)
    install_report(check, va)
    if ram:
        boot.write_bytes(body)
    print('N150_SUITE_STAGED=1 FILES='+str(len(payload))+' AUTOSTART=0'+(' RAM=1' if ram else ''))
    # The desktop minimum selects the mixer and FFmpeg. AVFormatReader
    # advertises S16LE as B_MEDIA_RAW_AUDIO. BMediaTrack still asks the
    # Media Kit plugin manager for a decoder, which requires raw_decoder.
    # Keep these stock additions local to the unified desktop package.
    return ('AddDriversToPackage audio hmulti : hda ;\n'
            'AddFilesToPackage add-ons media : hmulti_audio.media_addon ;\n'
            'AddFilesToPackage add-ons media plugins : raw_decoder ;\n'
            'local n150AV = '+' '.join('<tl18-av-file>'+spec[0] for spec in AV_SPECS.values())+' ;\n'
            'SEARCH on $(n150AV) = [ FDirName $(HAIKU_TOP) data system data n150-test-files ] ;\n'
            'AddFilesToPackage data : $(n150AV) ;\n'
            'local n150Tests =\n\t'+'\n\t'.join(sorted(payload))+'\n\t;\n'
            'n150Tests = $(n150Tests:G=tl18-test-files) ;\n'
            'SEARCH on $(n150Tests) = [ FDirName $(HAIKU_TOP) data system data n150-test-files ] ;\n'
            'AddFilesToPackage data n150-test : $(n150Tests) '+HELPER+' ;\n')


def verify_program(path, markers, tree, va, binaries):
    member = tree.resolve('/boot/system/'+path)
    data = binaries.get(member, b'')
    if path == RAM_PANEL:
        # The kernel driver is deliberately excluded from userland DT_NEEDED
        # closure. Require the exact classified packaged ELF, not a pathname
        # or a string-only fake. Retain the distinct kernel/user inventories.
        classified = (member in tree.kernel_images and member not in tree.images
                      and tree.kernel_images[member] == va.sha(data)
                      and data[:7] == b'\x7fELF\x02\x01\x01'
                      and data[16:20] == b'\x03\0>\0'
                      and tree.resolve('/boot/system/'+RAM_PANEL_LINK) == path)
    else:
        classified = member in tree.images
    va.require(member == path and classified and tree.files.get(member, 0) & 0o111
               and all(marker in data for marker in markers), 'missing manual test route '+path)


def verify(received, candidate, tree, va, binaries, ram=False):
    for path, markers in (MANUAL | RAM_PROGRAMS if ram else MANUAL).items():
        verify_program(path, markers, tree, va, binaries)
    for path in COMMANDS + (('/bin/cmp',) if ram else ()):
        member = tree.resolve(path)
        va.require(member in tree.images and tree.files.get(member, 0) & 0o111,
                   'missing or non-executable suite dependency '+path)
    if ram:
        member = tree.resolve('/bin/cmp')
        va.require(member == 'bin/cmp' and tree.file_owner.get(member) == CMP_PACKAGE,
                   'unexpected cmp provider')
    expected = files(candidate, va, ram=ram)
    va.require(set(received) == set(expected) | {HELPER}
               and all(received[name] == value for name, value in expected.items()),
               'missing or stale suite member')
    helper = received[HELPER]
    elf = tree.images.get(BASE+HELPER)
    va.require(elf and elf.soname == '_APP_' and tree.files[BASE+HELPER] == 0o755
               and va.ROOT in elf.needed and set(elf.needed) <= {va.ROOT, va.CPP, va.GCC}
               and all(token in helper for token in REPORT + (RAM_REPORT if ram else ()))
               and b'/dev/' not in helper, 'invalid report helper')
    print('N150_SUITE_ISO=PASS FILES='+str(len(received))+' REPORT_SHA256='+va.sha(helper)+(' RAM=1' if ram else ''))
