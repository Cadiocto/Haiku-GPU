#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile pinned RenkuOS KMessage and transformed loader/kernel blocks on Linux.

The base64 xz contains six unmodified MIT files from RenkuOS/Source
1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, with their original notices.
The other eight inputs come from the existing run002-gop test pin.
"""
import base64
import hashlib
import io
from pathlib import Path
import runpy
import subprocess
import sys
import tarfile
import tempfile

HERE = Path(__file__).resolve().parent
BOOT = HERE.parents[1] / 'experiments/run002/boot'
transform = runpy.run_path(str(BOOT / 'apply-renku-handoff.py'))


def run(*cmd, **kw):
    subprocess.run(cmd, check=True, **kw)


def sources(root):
    data = base64.b64decode((HERE / '1bc93cc.tar.xz.b64').read_bytes())
    assert hashlib.sha256(data).hexdigest() == 'd78527a62aa41a6a18b19ac7dbcece7ceaf44a1eeda99c0c9f01ec26b1b965b9'
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:xz') as tar:
        tar.extractall(root, filter='data')
    with tarfile.open(HERE.parent / 'run002-gop/pin/1bc93cc.tar.xz', 'r:xz') as tar:
        tar.extractall(root, filter='data')
    run('git', 'apply', '--no-index', '--whitespace=error-all',
        BOOT / 'renku-efi-inventory.patch', cwd=root)
    runpy.run_path(str(BOOT / 'apply-renku-gop.py'))['stage'](root)
    original = {root / name: (root / name).read_bytes() for name in transform['INPUTS']}
    for path in original:
        path.write_bytes(original[path] + b'\n')
        try:
            transform['stage'](root)
        except SystemExit as exc:
            assert 'handoff input drift' in str(exc)
        else:
            raise AssertionError('drift accepted ' + str(path))
        path.write_bytes(original[path])
        assert all(f.read_bytes() == data for f, data in original.items())
        assert not (root / transform['HEADER']).exists()
    transform['stage'](root)
    try:
        transform['stage'](root)
    except SystemExit as exc:
        assert 'already staged' in str(exc)
    else:
        raise AssertionError('second staging accepted')
    print('GOP_HANDOFF_DRIFT=PASS inputs=7 duplicate=rejected')


def generate(root):
    def read(name):
        return (root / transform[name]).read_text()

    def section(s, first, last):
        return s[s.index(first):s.index(last, s.index(first))]

    main = read('MAIN')
    order = ['n150_gate::init(', 'smp_cpu_rendezvous(&sCpuRendezvous2)',
             'arch_platform_init(', 'vm_init(&sKernelArgs)', 'boot_item_init()',
             'debug_init_post_vm(&sKernelArgs)', 'arch_platform_init_post_vm(&sKernelArgs)',
             'module_init(&sKernelArgs)']
    positions = [main.index(s) for s in order]
    assert positions == sorted(positions)
    print('GOP_HANDOFF_ORDER=PASS ' + ' -> '.join(order))
    loader, video, efi = read('LOADER'), read('VIDEO'), read('EXIT')
    entry = efi[efi.index('arch_start_kernel('):]
    order = ['n150_live_gop();', 'kBootServices->GetMemoryMap(',
             'kBootServices->ExitBootServices(', 'gop.exited =',
             'arch_mmu_post_efi_setup(memoryMapSize']
    positions = [entry.index(s) for s in order]
    assert positions == sorted(positions)
    generated = (
        section(efi, 'uint8_t* gN150EfiSlot', '// From entry.S')
        + video[video.index('bool\nn150_live_gop()') : video.rindex('#endif')]
        + '\nvoid clone_loader_args() {\n'
        + '#if defined(_BOOT_PLATFORM_EFI) && defined(__x86_64__)\n'
        + section(loader, 'const bool n150Fresh', 'platform_cleanup_devices();')
        + '}\nvoid enter_loader() {\n'
        + section(efi, 'const auto retained', '// Prepare to exit')
        + '#include "efi_mock.inc"\n'
        + section(efi, 'while (true)', '// Update EFI')
        + '}\n'
        + section(read('PLATFORM'), 'status_t\narch_platform_init_post_vm',
                  'status_t\narch_platform_init_post_thread'))
    (root / 'staged.inc').write_text(generated)


def test(root):
    for name in ['OS.h', 'TypeConstants.h', 'ByteOrder.h', 'KernelExport.h', 'Debug.h']:
        (root / name).write_text('#include "os.h"\n')
    flags = ['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
             '-Wno-multichar', '-D_BOOT_MODE', '-D_BOOT_PLATFORM_EFI', '-DKMESSAGE_CONTAINER_ONLY',
             '-fsanitize=undefined', '-fno-sanitize-recover=all',
             '-I', root, '-I', HERE, '-I', root / 'headers/private/kernel']
    run(*flags, '-Wno-sign-compare', '-Wno-unused-parameter', '-c',
        root / 'src/system/kernel/messaging/KMessage.cpp', '-o', root / 'kmessage.o')
    run(*flags, HERE / 'handoff.cpp', root / 'kmessage.o', '-o', root / 'test')
    sys.stdout.flush()
    run(root / 'test')


if __name__ == '__main__':
    if not __debug__:
        sys.exit('run without -O')
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        sources(root)
        generate(root)
        test(root)
