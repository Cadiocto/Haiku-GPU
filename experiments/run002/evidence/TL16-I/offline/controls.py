# SPDX-License-Identifier: MIT
"""Counterexamples applied to copies only, after validating original inputs."""
from contextlib import redirect_stdout
from copy import deepcopy
from io import StringIO
import runpy
import zipfile

from identity import metadata, read, require


def rejected(label, f, *args):
    with redirect_stdout(StringIO()):
        try:
            f(*args)
        except (ValueError, KeyError):
            pass
        else:
            raise ValueError('accepted corruption '+label)
    print('REJECTED', label)


def verify(repo, inputs, source, readers):
    run, jobs, artifacts = (read(inputs/(name+'.json')) for name in ('run', 'jobs', 'artifacts'))
    for key, value in (('head_branch', 'main'), ('run_number', 114), ('conclusion', 'failure'),
                       ('run_attempt', run['run_attempt']+1), ('referenced_workflows', [])):
        rejected(key, metadata, repo, {**run, key:value}, jobs, artifacts)
    changed = deepcopy(jobs)
    main, = [j for j in changed['jobs'] if j['name'] == 'live / offline-bcs0']
    stage, = [s for s in main['steps'] if s['name'].startswith('Stage 6 ')]
    stage['conclusion'] = 'skipped'
    rejected('stage 6 skipped', metadata, repo, run, changed, artifacts)
    for key, value in (('expired', True), ('workflow_run', {}), ('digest', 'sha256:0123')):
        changed = deepcopy(artifacts)
        changed['artifacts'][0][key] = value
        rejected('artifact '+key, metadata, repo, run, jobs, changed)

    sha = run['head_sha']
    guest = runpy.run_path(str(source/'experiments/run002/boot/verify-guest-report-bcs0.py'))['verify']
    extra = runpy.run_path(str(readers/'verify-live-extra.py'))
    with zipfile.ZipFile(inputs/'diagnostics.zip') as archive:
        report = archive.read('BCS0-QEMU-GUEST-REPORT.txt').decode('ascii')
        for old, new in ((sha, '0'*40), ('live_usb=1', 'live_usb=0'), ('matches=0', 'matches=1'),
                         ('gpu_submission=NONE', 'gpu_submission=PUBLISHED'),
                         ('dma_transition=NOT_STARTED', 'dma_transition=RESTORED'),
                         ('candidate_m2_v1=NOT_RUN build='+sha+'\n', ''),
                         ('capture=complete', 'capture=failed')):
            require(old in report, 'control missing '+old)
            rejected('guest '+old.strip(), guest, report.replace(old, new), sha)
        for target, needle in (
                ('add-ons/kernel/generic/n150_offscreen_review', b'candidate_m2/v1'),
                ('add-ons/kernel/drivers/bin/n150_run002', b'candidate_m2/v1'),
                ('bin/n150-candidate-report', b'candidate_m2_v1=NOT_RUN'),
                ('bin/n150-candidate-report', b'candidate_m2_v1=valid'),
                ('bin/n150-candidate-report', b'fill_a_x'),
                ('bin/n150-candidate-report', b'copy_a_b'),
                ('bin/n150-candidate-report', b'fill_a_y'),
                ('bin/n150-candidate-report', b'm2_job=')):
            blob = archive.read('native/'+target.split('/')[-1])
            require(needle in blob, 'control missing '+repr(needle))
            rejected(target+' '+needle.decode(), extra['check_elf'], blob.replace(needle, b'?'*len(needle)),
                     extra['TARGETS'][target], target)
    print('PASS 24 controls on copies, no target execution')
