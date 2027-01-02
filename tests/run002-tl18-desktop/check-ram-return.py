#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the Bash model through the production ZIP writer, then audit offline."""
import hashlib
import io
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
import zipfile


HERE = Path(__file__).resolve().parent
LAB = HERE
CLI = HERE.parents[1]/'experiments/run002/app_server/verify-ram-return.py'
suite = runpy.run_path(str(LAB/'check-ram-suite.py'))
reader = runpy.run_path(str(CLI))
build = suite['build']


def check_cli(path, expected, requested=build):
    result = subprocess.run([sys.executable, '-B', str(CLI), str(path), '--build', requested],
                            capture_output=True, text=True, timeout=10)
    if expected:
        assert result.returncode == 0 and not result.stderr, result
        assert 'RAM_RETURN=CONSISTENT build='+build in result.stdout
        assert 'sha256='+hashlib.sha256(path.read_bytes()).hexdigest() in result.stdout
        assert 'CPU=1 scanout=UNMEASURED hardware_verdict=NONE' in result.stdout
    else:
        assert result.returncode == 1 and not result.stdout, result
        assert result.stderr.startswith('RAM_RETURN=REJECTED reason='), result


def pack(files):
    # Use an independent writer with correct fresh CRCs, matching the
    # production ZIP metadata byte for byte. Mutations reach the parser.
    out = io.BytesIO()
    with zipfile.ZipFile(out, 'w') as archive:
        for name, data in files.items():
            entry = zipfile.ZipInfo(name)
            entry.create_system = 0
            archive.writestr(entry, data)
            entry.external_attr = 0
    return out.getvalue()


def mutations(blob):
    with zipfile.ZipFile(io.BytesIO(blob)) as archive:
        original = {name: archive.read(name) for name in archive.namelist()}
    assert pack(original) == blob
    faults = 0

    def reject(data, why):
        nonlocal faults
        try:
            reader['verify'](data, build)
        except reader['Rejected']:
            faults += 1
        else:
            raise AssertionError('accepted '+why)

    reject(blob[:-1], 'truncated archive')
    reject(blob+b'\0', 'hidden trailer')
    index = blob.rindex(b'BUILD.txt')
    reject(blob[:index]+b'b'+blob[index+1:], 'central name')
    index = blob.index(original['cpu.log'])
    reject(blob[:index]+bytes([blob[index] ^ 1])+blob[index+1:], 'unrelated log CRC')
    reject(pack(dict(original, extra=b'unknown')), 'extra member')
    reject(pack(dict(original, **{'BUILD.txt': (build+'\n').encode()})), 'commit-only manifest')
    for member in reader['REQUIRED']:
        reject(pack({k: v for k, v in original.items() if k != member}), 'missing '+member)

    def replace(name, old, new):
        # '*' edits all snapshots, preserving prefix equality.
        changed = original.copy()
        for key in original:
            if key == name or name == '*' and key in (
                    'before.log', 'desktop.log', 'after.log', 'mixed-kernel.log',
                    'hcp-kernel.log', 'vld-start.log', 'vld-kernel.log', 'final.log', 'kernel.log'):
                changed[key] = original[key].replace(old.encode(), new.encode())
        assert changed != original, (name, old)
        reject(pack(changed), name+' '+old)

    for name, old, new in (
        ('keepactive.log', 'team=100', 'team=101'),
        ('keepback.log', 'thread=11', 'thread=12'),
        ('keepback.log', 'bad_rgb=0', 'bad_rgb=1'),
        ('keepactive.log', 'b007332e45e42725', '0000000000000000'),
        ('BUILD.txt', build, '0'*40),
        ('BUILD.txt', '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d', 'f'*40),
        ('BUILD.txt', 'N150-Run.sh', 'old-Run.sh'),
        ('BUILD.txt', 'vp9-8.nvp', 'vp9-9.nvp'),
        ('RENKU-N150-EARLY.txt', 'stride=4800', 'stride=8000'),
        ('RENKU-N150-RUN002.txt', 'profile_v1=active', 'profile_v1=passive'),
        ('RENKU-N150-ROUTE.txt', 'route=ram_clone', 'route=ram_bind'),
        ('activate.log', 'ok=1', 'ok=0'),
        ('restore.log', 'ok=1', 'ok=1\nTL18_PANEL stop ok=1'),
        ('finish.log', 'completed_before=50', 'completed_before=49'),
        ('protocol.txt', 'TL18_PANEL stop ok=1', 'TL18_PANEL stop ok=0'),
        ('protocol.txt', 'begin restore', 'begin restore seconds=0\nend restore rc=0 seconds=0\nbegin restore'),
        ('protocol.txt', 'end returnview rc=0', 'end returnview rc=75'),
        ('protocol.txt', 'returned_generation=2', 'returned_generation=1'),
        ('protocol.txt', 'panel_return proof=confirmed', 'panel_return proof=unconfirmed'),
        ('protocol.txt', 'prior=none', 'prior=bind_failed'),
        ('protocol.txt', 'final gen=73', 'final gen=74'),
        ('protocol.txt', 'layers=3', 'layers=2'),
        ('*', 'frame_layers requests=5 verified=3', 'frame_layers requests=5 verified=2'),
        ('protocol.txt', 'stop=none', 'stop=failed'),
        ('before.log', 'publisher=71', 'publisher=73'),
        ('desktop.log', 'client=4', 'client=5'),
        ('final.log', 'restored=1', 'restored=0'),
        ('*', 'stage=ram_bind', 'stage=ram_start'),
        ('*', 'gen=73 client=4 seq=16', 'gen=73 client=4 seq=1'),
        ('*', 'BCS_PCI publisher=71', 'BCS_PCI publisher=70'),
        ('*', 'stage=boot x=0 y=0 w=1200 h=1920 pixels=2304000',
              'stage=boot x=0 y=0 w=1200 h=1000 pixels=1200000'),
        ('*', 'seq=2 stage=active', 'seq=1 stage=active'),
        ('*', 'generation=1 seq=2 stage=active', 'generation=2 seq=2 stage=active'),
        ('*', 'seq=50 status=0 restored=1', 'seq=49 status=0 restored=1'),
        ('kernel.log', 'stage=ram_resume', 'stage=ram_stop'),
        ('kernel.log', 'generation=2 seq=1', 'generation=1 seq=1'),
        ('kernel.log', 'publisher=71 generation=2', 'publisher=72 generation=2'),
        ('kernel.log', 'seq=2 stage=dirty', 'seq=1 stage=dirty'),
        ('kernel.log', 'stage=dirty x=4', 'stage=dirty x=801'),
        ('kernel.log', 'stage=dirty x=4 y=1', 'stage=dirty x=4 y=1919'),
        ('kernel.log', 'pixels=102400', 'pixels=102399'),
        ('kernel.log', 'x=4 y=1 w=400 h=256 pixels=102400',
                       'x=0 y=0 w=1200 h=1920 pixels=2304000'),
        ('kernel.log', 'pixels=102400 CPU=1', 'pixels=102400 CPU=0'),
        ('returnview.log', '971b60326d5a6d41', '071b60326d5a6d41'),
        ('returnview.log', 'bad_rgb=0', 'bad_rgb=1'),
        ('returnview.log', 'screen=1920x1200', 'screen=1200x1920'),
        ('returnview.log', 'sync_us=', 'sync_us=0/'),
        ('returnview.log', 'read_us=57', 'read_us=60000000'),
        ('returnview.log', 'read_us=', 'read_us=\0'),
        ('RESULTS.tsv', 'Release\tsession\towner\tPASS', 'Release\tsession\towner\tFAIL'),
        ('SUMMARY.txt', 'Release PASS', 'Release FAIL'),
    ):
        replace(name, old, new)
    lines = original['kernel.log'].splitlines(keepends=True)
    for extra in (lines[-1], lines[-2], lines[-5], b'N150_BCS_WORK gen=73 client=4 seq=51 '
                  b'fills=51 copies=51 regions=12 verified=1\n'):
        reject(pack(dict(original, **{'kernel.log': original['kernel.log']+extra})), 'late receipt')
    reject(pack(dict(original, **{'kernel.log': b''.join(lines[:-2]+lines[-2:][::-1])})),
           'reordered return frames')
    return faults


def manifest_pins(blob):
    # The synthetic positive archive proves the current staged suffix.
    # Reconstruct the prior manifest's *only* changed launcher digest,
    # and bind it exclusively to the exact published #165 build. These
    # are ledger tests, not a reconstruction of physical #165 evidence.
    with zipfile.ZipFile(io.BytesIO(blob)) as archive:
        files = {name: archive.read(name) for name in archive.namelist()}
    new = files['BUILD.txt']
    prior = b'1ceb603284b15b060b584fa50928033389cfc4978a12560adee06bba96ee2b74  N150-Run.sh'
    current = reader['re'].search(rb'(?m)^[0-9a-f]{64}  N150-Run.sh$', new).group(0)
    old = new.replace(current, prior)
    published = reader['RAM165_BUILD']
    assert hashlib.sha256(old.split(b'\n', 1)[1]).hexdigest() == reader['RAM165_MANIFEST_SHA']
    assert hashlib.sha256(new.split(b'\n', 1)[1]).hexdigest() == reader['MANIFEST_SHA']
    for candidate, manifest, accept in ((build,new,True),(published,old,True),
                                         (build,old,False),(published,new,False)):
        bound = dict(files, **{'BUILD.txt': manifest})
        for name in ('BUILD.txt', 'RENKU-N150-EARLY.txt', 'RENKU-N150-RUN002.txt', 'RENKU-N150-ROUTE.txt'):
            bound[name] = bound[name].replace(build.encode(), candidate.encode())
        try:
            reader['ledger'](bound,candidate)
        except reader['Rejected'] as exc:
            assert not accept and str(exc) == 'BUILD.txt candidate, OS or RAM suite mismatch', exc
        else:
            assert accept, 'crossed RAM manifest accepted'


def main():
    if not __debug__:
        raise RuntimeError('test assertions require an unoptimized Python interpreter')
    passed = refused = 0
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        suite['prepare'](work)
        for group in ('GOOD', 'PRE', 'START', 'WORK', 'FINISH', 'STOP', 'KEPT', 'PROOF'):
            for fault in suite[group]:
                suite['run'](work, fault)
                path = work/'boot/home/Desktop/N150-Results.zip'
                check_cli(path, group == 'GOOD')
                if group == 'GOOD':
                    passed += 1
                else:
                    refused += 1
                if fault == 'normal':
                    for other in (build[:12], '0'*40, '1'*40, build.upper()):
                        check_cli(path, False, other)
                    mutated = mutations(path.read_bytes())
                    manifest_pins(path.read_bytes())
                    print('RAM_MANIFEST_PINS=PASS correct=2 crossed_refused=2', flush=True)
            print(f'PASS RAM-RETURN {group} count={len(suite[group])}', flush=True)
    print(f'HOST_RAM_RETURN=PASS consistent={passed} rejected={refused} mutations={mutated} '
          'bad_build=4 fixtures=synthetic hardware=NOT_RUN')


if __name__ == '__main__':
    main()
