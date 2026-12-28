#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the private VA artifact boundary with a real, local component archive."""
import json
import os
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

import download as d

data = Path(sys.argv[1]).read_bytes()
sha = sys.argv[2]
digest = sys.argv[3]
d.require(d.sha(data) == digest, 'archive digest')
env = {'GITHUB_REPOSITORY': d.REPOSITORY, 'GITHUB_REF': 'refs/heads/'+d.BRANCH,
       'GITHUB_SHA': sha, 'GITHUB_RUN_ID': '114', 'GITHUB_RUN_NUMBER': '27'}
record = {'id': 4096, 'name': 'N150-native-components-27', 'expired': False,
          'digest': 'sha256:'+digest, 'size_in_bytes': len(data),
          'workflow_run': {'id': 114, 'head_sha': sha}}


def check(records, accept=False, changes=None):
    def request(path):
        if path == 'runs/114/artifacts?per_page=100':
            return json.dumps({'artifacts': records}).encode()
        d.require(path == 'artifacts/4096/zip', 'wrong artifact')
        return data

    with tempfile.TemporaryDirectory() as work, patch.dict(os.environ, {**env, **(changes or {})}), \
            patch.object(d, 'request', request):
        target = Path(work)/'download'
        try:
            d.download(sha, target, True)
        except ValueError:
            if accept:
                raise
            d.require(not target.exists(), 'unverified extraction')
        else:
            d.require(accept, 'accepted mismatched artifact')


check([record], True)
for key, value in (('expired', True), ('name', 'N150-native-components-26'),
                   ('digest', 'sha256:'+'1'*64), ('size_in_bytes', len(data)-1),
                   ('workflow_run', {'id': 113, 'head_sha': sha}),
                   ('workflow_run', {'id': 114, 'head_sha': 'f'*40})):
    check([{**record, key:value}])
check([])
check([record, record])
for key in ('GITHUB_REF', 'GITHUB_REPOSITORY', 'GITHUB_SHA'):
    check([record], changes={key:'other'})
print('PASS current-run artifact, 11 refusals before extraction')
