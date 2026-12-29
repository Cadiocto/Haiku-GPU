#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Fetch only a successful same-revision components artifact, read-only."""
import io
import os
import json
from pathlib import Path
import re
import subprocess as sp
import sys
import zipfile

import probes
import private_mesa as mesa
import private_va as va
import direct_live
from private_va import LICENSES, NAMES, inspect, require, sha

REPOSITORY = 'Cadiocto/Haiku-GPU'
WORKFLOW = '.github/workflows/n150-components.yml'
BRANCH = 'fix/intel-extreme-n150'


def request(path):
    return sp.check_output(['gh', 'api', 'repos/'+REPOSITORY+'/actions/'+path])


def extract(data, expected, target, with_checks=False, with_mesa=False, with_direct=False):
    require(sha(data) == expected, 'component ZIP SHA-256 mismatch')
    names = {'BUILD.txt'}
    names.update('media/'+k for k in (*NAMES, *LICENSES, 'MEDIA.sha256', 'inputs.txt',
        'config.h', 'config_components.h', 'PLAYER.sha256', 'MediaPlayer',
        'MediaPlayer-source.tar.gz', 'PLAYER-SOURCES.sha256', 'DECODER.sha256', 'ffmpeg-plugin',
        'ffmpeg-plugin-source.tar.gz', 'DECODER-SOURCES.sha256'))
    target.mkdir()
    (target/'media').mkdir()
    with zipfile.ZipFile(io.BytesIO(data)) as package:
        if 'native-components/media/'+va.DAV_LICENSE in package.namelist():
            names.add('media/'+va.DAV_LICENSE)
        if with_checks:
            names.update(probes.COMPONENTS)
            names.update('native-iris/'+k for k in probes.CLIENT)
        if with_mesa:
            require(with_checks, 'private Mesa requires the same-run client')
            names.update('native-mesa/'+k for k in mesa.FILES)
        if with_direct:
            require(with_mesa, 'Direct Live requires native Mesa')
            names.update('media/'+k for k in direct_live.HEADERS)
            names.update('native-direct/'+k for k in direct_live.FILES)
        for name in sorted(names):
            source = name if name.startswith(('native-iris/', 'native-mesa/', 'native-direct/')) else 'native-components/'+name
            require(package.namelist().count(source) == 1, 'missing or ambiguous '+source)
            info = package.getinfo(source)
            require(0 < info.file_size <= (64 << 20), 'bad component size '+source)
            (target/name).parent.mkdir(exist_ok=True, parents=True)
            (target/name).write_bytes(package.read(info))


def finished_run(candidate, desktop):
    # Push artifacts belong to the parent workflow, with a different run counter.
    path = '.github/workflows/n150-offline-pipeline.yml' if desktop else WORKFLOW
    events = ('push',) if desktop else ('push', 'workflow_dispatch')
    records = json.loads(request('workflows/'+Path(path).name+'/runs?head_sha='+candidate+
                                 '&status=success&per_page=100'))['workflow_runs']
    eligible = [r for r in records if r['head_sha'] == candidate and r['path'] == path
                and r['head_branch'] == BRANCH and r['event'] in events
                and r['head_repository']['full_name'] == REPOSITORY
                and r['status'] == 'completed' and r['conclusion'] == 'success']
    require(eligible, 'no successful components run for this exact revision')
    return max(eligible, key=lambda r: r['run_number'])


def download(candidate, target, current=False):
    require(re.fullmatch('[a-f0-9]{40}', candidate), 'expected a full source SHA')
    if current:
        require(os.environ.get('GITHUB_REPOSITORY') == REPOSITORY and
                os.environ.get('GITHUB_REF') == 'refs/heads/'+BRANCH and
                os.environ.get('GITHUB_SHA') == candidate, 'unexpected Live job identity')
        run = {key: int(os.environ['GITHUB_'+key.upper()]) for key in ('run_id', 'run_number')}
        run['id'] = run.pop('run_id')
        require(min(run.values()) > 0, 'invalid run id or number')
    else:
        run = finished_run(candidate, direct_live.enabled())
    items = json.loads(request('runs/'+str(run['id'])+'/artifacts?per_page=100'))['artifacts']
    matches = [a for a in items if a['name'] == 'N150-native-components-'+str(run['run_number'])
               and not a['expired'] and a['workflow_run']['head_sha'] == candidate
               and a['workflow_run']['id'] == run['id']]
    require(len(matches) == 1, 'missing or ambiguous components archive')
    artifact = matches[0]
    require(re.fullmatch('sha256:[a-f0-9]{64}', artifact['digest']), 'artifact digest absent')
    data = request('artifacts/'+str(artifact['id'])+'/zip')
    require(len(data) == artifact['size_in_bytes'], 'truncated artifact')
    extract(data, artifact['digest'][7:], target, with_checks=candidate != va.REF17,
            with_mesa=mesa.enabled(), with_direct=direct_live.enabled())
    if candidate != va.REF17:
        clients = probes.collect(target, candidate, va)
        if mesa.enabled():
            mesa.collect(target, candidate, clients, va)
    print('COMPONENT_RUN=%s ARTIFACT=%s ZIP_SHA256=%s' % (run['id'], artifact['id'], sha(data)))
    inspect(target, candidate)


if __name__ == '__main__':
    require(len(sys.argv) in (3, 4) and sys.argv[3:] in ([], ['--current-run']), 'usage')
    download(sys.argv[1], Path(sys.argv[2]), len(sys.argv) == 4)
