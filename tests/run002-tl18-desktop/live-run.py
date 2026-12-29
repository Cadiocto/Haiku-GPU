# SPDX-License-Identifier: MIT
"""Negative and positive host fixtures for the offline TL18 ELF and HPKG checks.
No fixture is a target executable. None is ever run or loaded.
"""
from pathlib import Path
import contextlib
import io
import runpy
import struct
import subprocess
import sys
import tempfile

base = Path(__file__).resolve().parents[2]/'experiments/run002'
sys.path.insert(0, str(base/'boot'))
from anyboot_hpkg import Package
audit = runpy.run_path(str(base/'app_server/verify-desktop-run.py'))
tool, server = audit['TOOL'], audit['SERVER']


def reject(fn, message):
    try:
        fn()
    except ValueError as exc:
        assert message in str(exc), exc
        return
    raise AssertionError('accepted ' + message)


def varint(n):
    if n < 128:
        return bytes([n])
    return bytes([(n & 127) | 128]) + varint(n >> 7)


def package(items, mode=0o755):
    # Raw test heap with a string table, two-level tree and data references.
    body, toc = b'', b'\0'
    for name, blob in items.items():
        for segment in name.split('/'):
            toc += varint(1 + 1024 + (3 << 7)) + segment.encode() + b'\0'
        toc += varint(1 + 2 + (2 << 7) + (1 << 11)) + mode.to_bytes(2, 'big')
        toc += varint(1 + 13 + (4 << 7) + (1 << 11)) + varint(len(blob)) + varint(len(body))
        toc += b'\0\0'
        body += blob
    toc += b'\0'
    length = len(body)+len(toc)
    head = struct.pack('>4sHHQHHIQQIIIIQQQ', b'hpkg', 80, 2, 80+length, 1, 0,
                       65536, length, length, 0, 0, 0, 0, len(toc), 1, 0)
    return Package(head+body+toc)


with tempfile.TemporaryDirectory() as work, contextlib.redirect_stdout(io.StringIO()):
    root = Path(work)
    exe = root/'command'
    def compile_elf(dst, source, *extra):
        subprocess.run(['g++', '-nostdlib', '-shared', '-fPIC', '-o', dst,
                        '-x', 'c++', '-', *extra], input=source, text=True, check=True)

    for name in ('root', 'be'):
        compile_elf(root/('lib'+name+'.so'), 'extern "C" int lib_'+name+'() { return 0; }')
    fixture = r'''
extern "C" int _get_next_image_info(), fs_stat_dev(), read_port_etc(), write_port_etc();
struct BScreen { static void ReadBitmap(); };
struct BView { static void CopyBits(); static void FillRegion(); };
const char* names[] = {"/boot/system/bin/n150_desktop_run","n150.tl18.vcs","n150.tl18.rcs",
    "/boot/system/servers/app_server", "--qualify-vcs", "--qualify-rcs", "TL18_QUAL op=",
    "--check-view", "TL18_VIEW_CHECK w=", "TL18_VIEW_TIMES screen=", "TL18_RUN route=", "TL18_DONE app_cpu_us="};
void client() {
    _get_next_image_info(); fs_stat_dev(); read_port_etc(); write_port_etc();
    BScreen::ReadBitmap(); BView::CopyBits(); BView::FillRegion();
}
'''
    def build(src):
        compile_elf(exe, src, '-Wl,-soname=_APP_', '-L'+work, '-Wl,--no-as-needed', '-lbe', '-lroot')
    def inspect():
        return audit['verify_elf'](exe, tool)
    reject(lambda: audit['verify_elf'](Path(sys.argv[1]), tool), 'native dependencies')
    build(fixture.replace('BView::CopyBits();', ''))
    reject(inspect, 'CopyBits')
    build(fixture+'extern "C" int __ioctl(); void prohibited() { __ioctl(); }')
    reject(inspect, 'device access')
    build(fixture.replace('n150.tl18.vcs', 'old'))
    reject(inspect, 'missing n150.tl18.vcs')
    build(fixture)
    binaries = {tool: inspect()}
    reject(lambda: audit['verify_elf'](exe, server), 'wrong app_server')
    build(fixture+'extern "C" int __ioctl(); void service() { __ioctl(); }'
          'const char* frame = "app_server TL18 frame_clock";')
    binaries[server] = audit['verify_elf'](exe, server)
    def verify(*args):
        audit['verify_package'](package(*args), binaries)
    verify(binaries)
    reject(lambda: verify({server:binaries[server]}), 'membership')
    reject(lambda: verify({**binaries, 'other/n150_desktop_run':b'a'}), 'membership')
    reject(lambda: verify({**binaries, tool:b'changed'}), 'permissions or bytes')
    reject(lambda: verify(binaries, 0o775), 'permissions or bytes')
    reject(lambda: verify(binaries, 0o644), 'permissions or bytes')
    reject(lambda: verify({**binaries, 'boot/job':b'/boot/system/bin/n150_desktop_run'}),
           'startup reference')
print('PASS synthetic ELF and HPKG reader fixtures, eleven rejections, no target execution')
