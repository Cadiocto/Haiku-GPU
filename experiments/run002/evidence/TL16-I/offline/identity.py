# SPDX-License-Identifier: MIT
"""Bind unmodified Actions JSON and archives to the TL16 Live commit."""
from datetime import datetime, timedelta
from pathlib import Path
import hashlib
import json
import re
import subprocess
import tarfile

PROJECT = 'Cadiocto/Haiku-GPU'
PROJECT_ID = 1503343420
BRANCH = 'fix/intel-extreme-n150'
BASE = '9ad0f05dcd3e12467e18aa602063db869a74b940'
READER_PATH = 'experiments/run002/evidence/TL12-REPLAY/offline'
READER_TREE = '57ea91ce40a3d1d104f348c242d818cedceb3cbf'
API = f'https://api.github.com/repos/{PROJECT}/actions'
LIVE = 'Upload qualified unbooted BCS0 Live ISO'
DIAG = 'Upload offline qualification diagnostics'
NAMES = {
    'live.zip': ('RenkuOS-N150-BCS0-Live-', LIVE),
    'diagnostics.zip': ('CP37D-BCS0-offline-evidence-', DIAG),
}


def require(ok, label):
    if not ok:
        raise ValueError(label)


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def unique(pairs):
    out = dict(pairs)
    require(len(pairs) == len(out), 'duplicate JSON key')
    return out


def read(path):
    return json.loads(path.read_bytes(), object_pairs_hook=unique)


def expect(d, **kwargs):
    for k, v in kwargs.items():
        require(type(d[k]) is type(v) and d[k] == v, f'wrong {k}: {d[k]!r}')


def numeric(d, *keys):
    for k in keys:
        require(type(d[k]) is int and d[k] > 0, 'bad integer '+k)


def time(s):
    require(s.endswith('Z'), 'not UTC')
    return datetime.fromisoformat(s)


def git(repo, *args):
    return subprocess.check_output(['git', '-C', repo, *args], text=True).strip()


def metadata(repo, run, jobs, artifacts):
    for key in ('repository', 'head_repository'):
        expect(run[key], full_name=PROJECT, id=PROJECT_ID)
    numeric(run, 'id', 'run_number', 'run_attempt')
    rid, n, attempt, commit = (run[k] for k in ('id', 'run_number', 'run_attempt', 'head_sha'))
    require(n > 114 and re.fullmatch('[a-f0-9]{40}', commit), 'pre-TL16 run or invalid commit')
    html = f'https://github.com/{PROJECT}/actions/runs/{rid}'
    url = f'{API}/runs/{rid}'
    expect(run, head_branch=BRANCH, name='CP37-D BCS0 Offline Pipeline',
           path='.github/workflows/n150-offline-pipeline.yml', workflow_id=463897457, event='push',
           status='completed', conclusion='success', html_url=html, url=url, jobs_url=url+'/jobs',
           artifacts_url=url+'/artifacts')
    callee, = run['referenced_workflows']
    expect(callee, path=f'{PROJECT}/.github/workflows/n150-live.yml@{commit}',
           sha=commit, ref='refs/heads/'+BRANCH)
    require(git(repo, 'rev-parse', commit+'^{commit}') == commit and
            git(repo, 'merge-base', BASE, commit) == BASE, 'missing TL16-B ancestry')
    require(git(repo, 'rev-parse', commit+':'+READER_PATH) == READER_TREE, 'unpinned reader tree')
    parent, = git(repo, 'show', '-s', '--format=%P', commit).split()
    tree = git(repo, 'rev-parse', commit+'^{tree}')
    expect(run['head_commit'], id=commit, tree_id=tree)
    require(run['head_commit']['message'].strip() == git(repo, 'show', '-s', '--format=%B', commit),
            'commit message')
    start = time(run['run_started_at'])
    end = time(run['updated_at'])
    require(time(run['created_at']) <= start <= end, 'attempt times')
    expect(jobs, total_count=2)
    if 'jobs' in run:
        require(run['jobs'] == jobs['jobs'], 'divergent inline jobs')
    job = {j['name']: j for j in jobs['jobs']}
    require(len(job) == len(jobs['jobs']) == len({j['id'] for j in job.values()}) == 2, 'unique jobs')
    for j in job.values():
        numeric(j, 'id')
        jid = j['id']
        expect(j, run_id=rid, run_attempt=attempt, workflow_name=run['name'], head_sha=commit,
               head_branch=BRANCH, status='completed', run_url=url, url=f'{API}/jobs/{jid}',
               html_url=f'{html}/job/{jid}', labels=['ubuntu-24.04'])
    expect(job['live / bcs0-live'], conclusion='skipped', steps=[])
    main = job['live / offline-bcs0']
    expect(main, conclusion='success')
    steps = main['steps']
    workflow = git(repo, 'show', commit+':.github/workflows/n150-live.yml').split('\n  offline-bcs0:\n')[1]
    declared = re.findall(r'^      - name: (.+)$', workflow, re.M)
    require([s['name'] for s in steps] == ['Set up job', *declared, 'Post Checkout pinned RenkuOS source',
                                         'Post Checkout candidate branch', 'Complete job'], 'missing or incorrect steps')
    require([int(m[1]) for name in declared if (m := re.match(r'^Stage (\d+) ', name))] == list(range(7)) and
            'Install TCG, OVMF and VGA firmware for a disposable copy' in declared and
            declared[-2:] == [LIVE, DIAG], 'offline stages or QEMU step')
    indices = [s['number'] for s in steps]
    require(indices == sorted(set(indices)) and indices[:-3] == list(range(1, len(declared)+2)),
            'step numbering')
    # Runner clocks may differ slightly from the Actions service clock.
    skew = timedelta(seconds=5)
    before = start-skew
    for s in steps:
        numeric(s, 'number')
        expect(s, status='completed', conclusion='success')
        require(before <= time(s['started_at']) <= time(s['completed_at']) <= end+skew, 'step time '+s['name'])
        before = time(s['completed_at'])
    expect(artifacts, total_count=2)
    records = {a['name']: a for a in artifacts['artifacts']}
    require(len(records) == len(artifacts['artifacts']) == len({a['id'] for a in records.values()}) == 2,
            'unique artifacts')
    print('BUILD', commit, 'PARENT', parent, 'TREE', tree)
    print('RUN', rid, 'NUMBER', n, 'ATTEMPT', attempt, 'STEPS', len(steps), html)
    out = {}
    for fname, (prefix, stage) in NAMES.items():
        a = records[prefix+str(n)]
        numeric(a, 'id', 'size_in_bytes')
        link = f"{API}/artifacts/{a['id']}"
        expect(a, expired=False, url=link, archive_download_url=link+'/zip')
        expect(a['workflow_run'], id=rid, head_sha=commit, head_branch=BRANCH,
               head_repository_id=PROJECT_ID, repository_id=PROJECT_ID)
        dt = time(a['created_at'])
        step, = [s for s in steps if s['name'] == stage]
        require(start <= dt <= end and dt <= time(a['updated_at']) < time(a['expires_at']) and
                time(step['started_at'])-skew <= dt <= time(step['completed_at'])+skew,
                'artifact outside attempt or upload '+fname)
        require(re.fullmatch('sha256:[a-f0-9]{64}', a['digest']), 'artifact digest '+fname)
        print(fname, a['id'], a['size_in_bytes'], a['digest'], f"{html}/artifacts/{a['id']}")
        out[fname] = a
    return parent, out


def bind(repo, inputs):
    files = ('run.json', 'jobs.json', 'artifacts.json', *NAMES)
    hashes = {}
    for name in files:
        p = inputs/name
        require(p.is_file() and not p.is_symlink() and 0 < p.stat().st_size <= 1024**3, 'input '+name)
        hashes[name] = digest(p)
    run, jobs, artifacts = (read(inputs/name) for name in files[:3])
    parent, expected = metadata(repo, run, jobs, artifacts)
    for name, a in expected.items():
        expect(a, size_in_bytes=(inputs/name).stat().st_size, digest='sha256:'+hashes[name])
    Path('INPUTS.sha256').write_text(''.join(f'{h}  {n}\n' for n, h in hashes.items()))
    return run, parent


def checkout(repo, sha, dest):
    # Extract only the commit's readers and controls. Never consult a mutable checkout.
    dest.mkdir()
    with subprocess.Popen(['git', '-C', repo, 'archive', sha, READER_PATH, 'experiments/run002/boot',
                           'experiments/run002/kernel/live-capture-bcs0.sh',
                           'experiments/run002/evidence/RC2-image.sha256', 'experiments/run002/VtdPredecessor.cpp',
                           'tests/run002_native_stack.py'],
                          stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as t:
            t.extractall(dest, filter='data')
        require(proc.wait() == 0, 'git archive')
