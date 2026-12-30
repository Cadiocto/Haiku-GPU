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
    # Raw test heap with a string table, nested tree and data references.
    body, toc, tree = b'', b'\0', {}
    for name, blob in items.items():
        *parents, leaf = name.split('/')
        node = tree
        for segment in parents:
            node = node.setdefault(segment, {})
        node[leaf] = blob

    def emit(directory):
        nonlocal toc, body
        for segment, blob in directory.items():
            toc += varint(1 + 1024 + (3 << 7)) + segment.encode() + b'\0'
            if isinstance(blob, dict):
                emit(blob)
            else:
                toc += varint(1 + 2 + (2 << 7) + (1 << 11)) + mode.to_bytes(2, 'big')
                toc += varint(1 + 13 + (4 << 7) + (1 << 11)) + varint(len(blob)) + varint(len(body))
                body += blob
            toc += b'\0'
    emit(tree)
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
extern "C" int posix_spawn(), waitpid(), pthread_create(), pthread_join(), _get_next_team_info();
struct BAlert { int Go(); };
struct BApplication { BApplication(const char*, int*); };
struct BRect {}; struct pattern {}; struct BWindow; struct BBitmap; struct BRegion;
struct BScreen {
    BScreen(BWindow*); static void ReadBitmap(BBitmap*, bool, BRect*);
    static void Frame(); static void IsValid();
};
struct BView { static void CopyBits(BRect, BRect); static void FillRegion(BRegion*, pattern); void Sync() const; };
const char* names[] = {"/boot/system/bin/n150_desktop_run","n150.tl18.vcs","n150.tl18.rcs","n150.tl18.ip",
    "/boot/system/servers/app_server", "--qualify-vcs", "--qualify-rcs", "--qualify-vcs-ip", "TL18_QUAL op=",
    "/boot/home/Desktop/N150 GPU Test", "/boot/home/config/settings/N150-Run.sh",
    "/boot/home/Desktop/N150-Results.zip", "application/x-vnd.RenkuOS-N150GPUTest",
    "--present-gl", "N150_GL_WINDOW w=", "--check-view", "TL18_VIEW_CHECK w=", "TL18_VIEW_TIMES screen=", "TL18_RUN route=", "TL18_DONE app_cpu_us="};
void client() {
    _get_next_image_info(); fs_stat_dev(); read_port_etc(); write_port_etc();
    int init; BApplication app("view", &init); _get_next_team_info();
    BAlert().Go(); posix_spawn(); waitpid(); pthread_create(); pthread_join();
    BScreen window(nullptr);
    BScreen::ReadBitmap(nullptr, false, nullptr); BView::CopyBits({}, {}); BView::FillRegion(nullptr, {});
    BScreen::Frame(); BScreen::IsValid(); BView().Sync();
}
'''
    def build(src):
        compile_elf(exe, src, '-Wl,-soname=_APP_', '-L'+work, '-Wl,--no-as-needed', '-lbe', '-lroot')
    def inspect():
        return audit['verify_elf'](exe, tool)
    reject(lambda: audit['verify_elf'](Path(sys.argv[1]), tool), 'native dependencies')
    build(fixture.replace('BView::CopyBits({}, {});', ''))
    reject(inspect, 'CopyBits')
    build(fixture+'extern "C" int __ioctl(); void prohibited() { __ioctl(); }')
    reject(inspect, 'device access')
    build(fixture.replace('n150.tl18.vcs', 'old'))
    reject(inspect, 'missing n150.tl18.vcs')
    for call, reason in [('BView().Sync();', 'BView::Sync'), ('BScreen::Frame();', 'BScreen::Frame'),
                         ('BAlert().Go();', 'BAlert::Go'), ('posix_spawn();', 'posix_spawn'),
                         ('waitpid();', 'waitpid'), ('pthread_create();', 'pthread_create'),
                         ('pthread_join();', 'pthread_join'), ('N150 GPU Test', 'N150 GPU Test'),
                         ('--present-gl', '--present-gl'), ('N150_GL_WINDOW w=', 'N150_GL_WINDOW w='),
                         ('N150-Run.sh', 'N150-Run.sh'), ('N150-Results.zip', 'N150-Results.zip'),
                         ('RenkuOS-N150GPUTest', 'RenkuOS-N150GPUTest'),
                         ('BScreen window(nullptr);', 'BScreen::BScreen'),
                         ('BScreen::ReadBitmap(nullptr, false, nullptr);', 'BScreen::ReadBitmap'),
                         ('BScreen::IsValid();', 'BScreen::IsValid'), ('TL18_VIEW_TIMES', 'TL18_VIEW_TIMES')]:
        build(fixture.replace(call, ''))
        reject(inspect, reason)
    build(fixture)
    binaries = {tool: inspect()}
    reject(lambda: audit['verify_elf'](exe, server), 'wrong app_server')
    build(fixture+'extern "C" int __ioctl(); void service() { __ioctl(); }'
          'const char* frame = "app_server TL18 frame_clock";'
          'const char* layer = "app_server TL18 frame_layers";'
          'const char* front = "app_server TL18 frame_front";')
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
    # A name such as v70 is not v7, even if an old substring check matched.
    prefix = b'generic/n150_offscreen_review/render_service/v'
    def service(versions):
        return binaries[server]+b'generic/n150_offscreen_review/v5\0'+b''.join(prefix+v for v in versions)
    members = {member: service([b'7\0']) for member in audit['SERVICE_MEMBERS']}
    peer = b'generic/n150_platform_46d4_contract/peer/v'
    for member in audit['PEER_MEMBERS']:
        members[member] = members.get(member, binaries[server]) + peer + b'3\0'
    def verify_service(files):
        pkg = package({**binaries, **files})
        audit['verify_package'](pkg, binaries)
        audit['verify_service'](pkg.file)
    verify_service(members)
    for member in audit['SERVICE_MEMBERS']:
        for versions in ([], [b'6\0'], [b'70\0'], [b'7'], [b'7\0', b'6\0']):
            broken = {**members, member: service(versions)}
            reject(lambda: verify_service(broken), 'missing or mixed')
    for member in audit['PEER_MEMBERS']:
        for versions in ([], [b'1\0'], [b'2\0'], [b'30\0'], [b'3'], [b'3\0', b'2\0']):
            broken = {**members, member: members[member].split(peer)[0]
                      + b''.join(peer+v for v in versions)}
            reject(lambda: verify_service(broken), 'missing or mixed peer v3')
print('PASS synthetic ELF and HPKG reader fixtures, 26 client/package, 15 service and 12 peer rejections, no target execution')
