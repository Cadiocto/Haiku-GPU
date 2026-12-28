#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay Live M2 receipts without executing any target code."""
import contextlib
import hashlib
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

import archive
import controls
import identity
import m2
import readers


def step(label, task, *args):
    log = Path(label+'.log')
    try:
        with log.open('x') as out, contextlib.redirect_stdout(out):
            if callable(task):
                result = task(*args)
            else:
                subprocess.run([sys.executable, '-B', task, *args], check=True,
                               stdout=out, stderr=subprocess.STDOUT)
                result = None
    except Exception:
        print('FAIL', label, file=sys.stderr)
        print('\n'.join(log.read_text(errors='replace').splitlines()[-12:]), file=sys.stderr)
        raise
    print('PASS', label, flush=True)
    return result


def loader(tools, iso):
    image = bytearray()
    sha = runpy.run_path(str(tools/'verify-live-extra.py'))['loader_from_iso'](iso, image=image)
    Path('BOOTX64.EFI').write_bytes(image)
    identity.require(identity.digest(Path('BOOTX64.EFI')) == sha, 'extracted EFI')
    print('BOOTX64_EFI_SHA256='+sha)


def replay(repo, inputs, work):
    run, parent = step('identity', identity.bind, repo, inputs)
    sha = run['head_sha']
    n, rid = str(run['run_number']), str(run['id'])
    print('SOURCE', sha, 'RUN', rid, 'NUMBER', n)
    src, tools = work/'source', work/'readers'
    identity.checkout(repo, sha, src)
    step('readers', readers.prepare, src, tools, sha)
    step('archives', archive.archives, inputs, parent, src)
    iso = Path(archive.ISO)
    diag = inputs/'diagnostics.zip'
    step('verify-live', tools/'verify-live-extra.py', inputs/'live.zip', diag, iso, sha, rid, n,
         '--github', inputs/'run.json', inputs/'artifacts.json')
    step('check-loader', tools/'check-loader.py', iso, diag)
    step('extract-efi', loader, tools, iso)
    step('verify-native', tools/'verify-native.py', diag)
    step('check-live-closure', src/'experiments/run002/boot/check-live-closure.py', iso)
    step('inspect-image', tools/'inspect-image.py', iso, diag, '--source', src, '--keep', 'extracted')
    step('closure', tools/'closure.py', iso)
    step('m2-elf', m2.inspect, Path('extracted'), sha)
    step('qemu', archive.qemu, diag, sha, src)
    step('controls', controls.verify, repo, inputs, src, tools)
    # Bind again after extraction, so receipt replacement while running is detected.
    for row in Path('INPUTS.sha256').read_text().splitlines():
        h, name = row.split('  ')
        identity.require(h == identity.digest(inputs/name), 'inputs changed '+name)
    summary = f"""TL16_M2_LIVE_STATIC_REPLAY=PASS
SOURCE_SHA={sha}
RUN_ID={rid}
NUMBER={n}
ATTEMPT={run['run_attempt']}
ISO_SHA256={identity.digest(iso)}
HPKG_SHA256={identity.digest(Path('haiku.hpkg'))}
EFI_SHA256={identity.digest(Path('BOOTX64.EFI'))}
CI_QEMU_USB=PASS
FOREIGN_VGA_M2=NOT_RUN
FOREIGN_VGA_DMA=NOT_STARTED
QEMU_RECEIPT=PASS
LOCAL_BOOT=NOT_PERFORMED
TARGET_CODE_EXECUTED_LOCALLY=0
PHYSICAL_N150=UNTESTED
HARDWARE_ACCEPTANCE=NOT_CLAIMED
"""
    hashes = ''.join(f'{identity.digest(p)}  {p}\n' for p in sorted(Path('.').rglob('*')) if p.is_file())
    hashes += hashlib.sha256(summary.encode()).hexdigest()+'  RESULT.txt\n'
    Path('OUTPUTS.sha256').write_text(hashes)
    Path('RESULT.txt').write_text(summary)
    print(summary, end='')


if __name__ == '__main__':
    identity.require(__debug__, 'Python assertions disabled')
    with tempfile.TemporaryDirectory() as temp:
        replay(Path(sys.argv[1]), Path(sys.argv[2]), Path(temp))
