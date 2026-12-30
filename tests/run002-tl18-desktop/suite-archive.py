#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the Live writer with just libc. Verify ZIP32 bytes and fail-closed paths."""
import os
from pathlib import Path
import subprocess as sp
import tempfile
import zipfile

HERE = Path(__file__).resolve().parents[2] / 'experiments/run002/app_server'
NAMES = """SUMMARY.txt BUILD.txt RESULTS.tsv RENKU-N150-EARLY.txt RENKU-N150-RUN002.txt RENKU-N150-ROUTE.txt
metrics.txt protocol.txt kernel.log before.log desktop.log after.log view.log cpu.log server.log rcs.log
vcs.log resume.log return.log loader.log compute.log draw.log texture.log triangle.log blend.log depth.log present.log av.log av24.log av30.log av60.log reference.log video.log mixed.log mixed-kernel.log finish.log final.log
main.log mainback.log ten.log tenback.log mainclip.log tenclip.log hcp-kernel.log
vpzero.log vpzeroback.log vptwo.log vptwoback.log vpclip.log deepclip.log
vldready.log vld-start.log vld60.log vldback.log vld-kernel.log
video/SUMMARY.txt video/player.log video/window.log video/h264-ip.log video/hevc-main.log
video/hevc-main10.log video/vp9-8.log video/vp9-10.log video/av1-8.log video/av1-10.log""".split()
CLIENT = r'''
#include "N150SuiteArchive.h"
static const char* fault="";
extern "C" ssize_t __real_write(int,const void*,size_t);
extern "C" ssize_t __real_pwrite(int,const void*,size_t,off_t);
extern "C" int __real_fsync(int);
extern "C" ssize_t __wrap_write(int fd,const void* p,size_t n) {
    if (!strcmp(fault,"changed") && n==16384 && truncate("run/BUILD.txt",1)) return -1;
    if ((!strcmp(fault,"body") && n==16384) || (!strcmp(fault,"directory") && n==46)
        || (!strcmp(fault,"end") && n==22)) --n;
    return __real_write(fd,p,n);
}
extern "C" ssize_t __wrap_pwrite(int fd,const void* p,size_t n,off_t pos) {
    return __real_pwrite(fd,p,n-(!strcmp(fault,"crc")),pos);
}
extern "C" int __wrap_fsync(int fd) {
    return !strcmp(fault,"sync") ? -1 : __real_fsync(fd);
}
int main(int argc,char** argv) {
    if (argc!=4) return 2;
    fault=argv[3];
    return n150_archive::save(argv[1],argv[2]);
}
'''


def test(work):
    exe = work / 'pack'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O2',
            '-fno-rtti', '-fno-exceptions', '-fsanitize=undefined', '-fno-sanitize-recover=all',
            '-Wl,--wrap=write,--wrap=pwrite,--wrap=fsync', '-I'+str(HERE), '-x', 'c++', '-', '-o', exe],
           input=CLIENT, text=True, check=True)
    root = work / 'run'
    root.mkdir()
    dest = work / 'result.zip'
    failures = 0

    def reject(source=root, target=dest, fault=''):
        nonlocal failures
        before = os.path.lexists(target)
        p = sp.run([exe, source, target, fault], cwd=work, timeout=10)
        assert p.returncode == 1 and os.path.lexists(target) == before, (source, target, fault, p)
        failures += 1

    def accept(names, target=dest):
        sp.run([exe, root, target, ''], cwd=work, check=True, timeout=10)
        with zipfile.ZipFile(target) as z:
            assert z.testzip() is None and z.namelist() == names
            for entry in z.infolist():
                assert entry.compress_type == zipfile.ZIP_STORED
                assert entry.file_size == entry.compress_size
                assert entry.date_time == (1980, 1, 1, 0, 0, 0)
                assert z.read(entry) == (root / entry.filename).read_bytes()

    reject()
    (root / 'SUMMARY.txt').write_bytes('Итог испытаний\n'.encode() + bytes(range(256))*130)
    reject()
    (root / 'BUILD.txt').write_bytes(b'123456789')
    (root / 'extra.log').write_bytes(b'excluded')
    (root / 'another.txt').symlink_to('extra.log')
    accept(NAMES[:2])
    original = dest.read_bytes()
    reject()
    assert dest.read_bytes() == original
    dest.unlink()
    reject('run')
    reject(target='result.zip')
    reject(str(root)+'/../run')
    reject(target=str(work)+'/../'+work.name+'/result.zip')
    reject(target=root / 'cpu.log')
    alias = work / 'alias'
    alias.symlink_to(work, target_is_directory=True)
    reject(alias / 'run')
    reject(target=alias / 'result.zip')
    alias.unlink()
    alias.symlink_to(root, target_is_directory=True)
    reject(alias)
    dest.symlink_to(root / 'BUILD.txt')
    reject()
    assert dest.is_symlink() and (root / 'BUILD.txt').read_bytes() == b'123456789'
    dest.unlink()
    log = root / 'kernel.log'
    log.symlink_to('extra.log')
    reject()
    log.unlink()
    log.symlink_to('missing')
    reject()
    log.unlink()
    os.link(root / 'extra.log', log)
    reject()
    log.unlink()
    os.mkfifo(log)
    reject()
    log.unlink()
    log.mkdir()
    reject()
    log.rmdir()
    with log.open('wb') as f:
        f.truncate(32*1024*1024+1)
    reject()
    log.unlink()
    for name in NAMES[2:6]:
        with (root / name).open('wb') as f:
            f.truncate(32*1024*1024)
    reject()
    for name in NAMES[2:6]:
        (root / name).unlink()
    video = root / 'video'
    video.symlink_to(root, target_is_directory=True)
    reject()
    video.unlink()
    video.mkdir()
    (video / 'player.log').symlink_to('../extra.log')
    reject()
    (video / 'player.log').unlink()
    (video / 'unused.log').write_bytes(b'excluded')
    for n, name in enumerate(NAMES[2:]):
        (root / name).write_bytes(bytes([n])*n)
    accept(NAMES, root / 'result.zip')
    accept(NAMES)
    assert dest.read_bytes() == (root / 'result.zip').read_bytes()
    dest.unlink()
    for stage in ('body', 'crc', 'directory', 'end', 'sync', 'changed'):
        reject(fault=stage)
    print(f'PASS suite ZIP32 STORE entries={len(NAMES)} CRC=OK refusals={failures} HOST=1')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as work:
        test(Path(work).resolve())
