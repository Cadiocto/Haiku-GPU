#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Bind a clean source tree and immutable archives to the recorded Actions run."""
from pathlib import Path
import datetime, hashlib, json, os, re, stat, subprocess, sys, tarfile, zipfile

PROJECT = 'Cadiocto/Haiku-GPU'
BASE = '96ec1ba15c7eedfead710d63216231f111cdce74'
BRANCH = 'fix/intel-extreme-n150'


def check(ok, label):
    if not ok:
        raise ValueError(label)


def sha(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def read(path):
    return json.loads(path.read_bytes())


def extract(path, destination):
    destination.mkdir()
    with zipfile.ZipFile(path) as z:
        names = [i.filename.rstrip('/') for i in z.infolist()]
        check(len(names) == len(set(names)), 'duplicate member')
        for i in z.infolist():
            check(all(p not in ('', '.', '..') for p in i.filename.rstrip('/').split('/'))
                  and '\\' not in i.filename and not stat.S_ISLNK(i.external_attr >> 16),
                  'unsafe member')
        z.extractall(destination)


def prepare(repo, inputs, work, component):
    def git(*args):
        return subprocess.check_output(['git', '-C', repo, *args], text=True).strip()

    prefix = 'component-' if component else ''
    run = read(inputs / (prefix + 'run.json'))
    if 'jobs' not in run:
        jobs = read(inputs / (prefix + 'jobs.json'))
        check(len(jobs['jobs']) == jobs['total_count'], 'incomplete jobs')
        run['jobs'] = jobs['jobs']
    artifacts = read(inputs / (prefix + 'artifacts.json'))
    for k in ('repository', 'head_repository'):
        check(run[k]['full_name'] == PROJECT and run[k]['id'] == 1503343420, 'wrong repository')
    rid, n, attempt, commit = (run[k] for k in ('id', 'run_number', 'run_attempt', 'head_sha'))
    check(run['head_branch'] == BRANCH and run['event'] == 'push' and
          run['status'] == 'completed' and run['conclusion'] == 'success' and
          run['html_url'] == f'https://github.com/{PROJECT}/actions/runs/{rid}' and
          all(type(i) == int and i > 0 for i in (rid, n, attempt)) and
          n > (9 if component else 112), 'unqualified workflow or stale number')
    check(re.fullmatch('[a-f0-9]{40}', commit) and git('rev-parse', commit+'^{commit}') == commit
          and git('merge-base', BASE, commit) == BASE and commit != BASE, 'TL14 source ancestry')
    minimum = ('85d9fb05033a3eac6c7affdb2fb9611f76644d0f' if component
               else '87e605b28c70a213e09511fd8c963a53cd8a0220')
    check(git('merge-base', minimum, commit)==minimum, 'missing TL14 changes')
    parent = git('rev-parse', commit+'^')
    tree = git('rev-parse', commit+'^{tree}')
    if component:
        check(run['path'] == '.github/workflows/n150-components.yml', 'component workflow path')
        j, = run['jobs']
        check(j['run_id'] == rid and j['run_attempt'] == attempt and j['head_sha'] == commit
              and j['name'] == 'native-components' and j['conclusion'] == 'success'
              and j['status'] == 'completed' and len(j['steps']) >= 5
              and all(s['status'] == 'completed' and s['conclusion'] == 'success' for s in j['steps']),
              'component job')
        wanted = {f'N150-native-components-{n}': 'components.zip'}
    else:
        check(run['path'] == '.github/workflows/n150-offline-pipeline.yml', 'Live workflow path')
        wanted = {f'CP37D-BCS0-offline-evidence-{n}': 'diagnostics.zip',
                  f'RenkuOS-N150-BCS0-Live-{n}': 'live.zip'}
    check(artifacts['total_count'] == len(artifacts['artifacts']) == len(wanted), 'artifact count')
    date = datetime.datetime.fromisoformat
    for a in artifacts['artifacts']:
        name = wanted.pop(a['name'])
        path = inputs/name
        check(not a['expired'] and a['workflow_run']['id'] == rid
              and a['workflow_run']['head_sha'] == commit
              and date(run['run_started_at']) <= date(a['created_at']) <= date(run['updated_at'])
              and a['size_in_bytes'] == path.stat().st_size and a['digest'] == 'sha256:'+sha(path),
              'unbound artifact '+name)
        print(name, a['id'], a['size_in_bytes'], a['digest'])
    print('RUN', rid, 'ATTEMPT', attempt, 'NUMBER', n, 'COMMIT', commit, 'TREE', tree)
    (work/(prefix+'ids')).write_text(f'{commit} {rid} {n} {attempt}\n')
    src = work/(prefix+'source')
    src.mkdir()
    paths = ['experiments/run002/integration', 'experiments/run002/media'] if component else []
    # Git archive rather than the mutable worktree. No export-subst permitted on tested scripts.
    with subprocess.Popen(['git', '-C', repo, 'archive', commit, *paths], stdout=subprocess.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout, mode='r|') as t:
            t.extractall(src, filter='data')
        check(proc.wait() == 0, 'git archive')
    if not component:
        (work/'logs').mkdir()
        for name, value in [('run', run), ('artifacts', artifacts),
                            ('remote-build', dict(sha=commit, parent=parent, tree=tree))]:
            (work/'logs'/(name+'.json')).write_text(json.dumps(value))
        return
    root = work/'components'
    extract(inputs/'components.zip', root)
    rows = (root/'source.txt').read_text().splitlines()
    for k, v in [('CANDIDATE', commit), ('TREE', tree), ('RUN_ID', rid), ('ATTEMPT', attempt)]:
        check([r for r in rows if r.startswith(k+'=')] == [f'{k}={v}'], 'components '+k)
    media = root/'native-components/media'
    check('NATIVE_COMPONENTS=PASS' in (root/'build.log').read_text(), 'missing build receipt')
    manifests = [(media.parent,'OUTPUTS.sha256'),(media,'MEDIA.sha256'),(media,'PLAYER.sha256')]
    if n >= 9:
        manifests.append((media.parent,'HOST.sha256'))
    for folder, manifest in manifests:
        listed = set()
        for row in (folder/manifest).read_text().splitlines():
            h, name = row.split('  ')
            p = (folder/name).resolve()
            check(p.is_relative_to(folder.resolve()) and p not in listed and h == sha(p), manifest)
            listed.add(p)
        if manifest == 'HOST.sha256':
            required=['TL12_RETURN_EXTRA','MODULE_REFS']
            if 'run_host SURFACE_HOST ' in (src/'experiments/run002/integration/qualify-host.sh').read_text():
                required.append('SURFACE_HOST')
                controls=(folder/'SURFACE_HOST.log').read_text().splitlines()
                check(controls.count("CPU RCS readback, dual rotation and nested producer checks passed")==2,
                      'missing scalar or SIMD exercises')
            required.append('FULL_HOST')
            check({p.name for p in listed} == {n+'.log' for n in required} | {'HOST.txt'}, 'host manifest')
            check((folder/'HOST.txt').read_text().splitlines() ==
                  [n+'=0' for n in required], 'host codes')
            matrix = (folder/'TL12_RETURN_EXTRA.log').read_text().splitlines()
            refs = (folder/'MODULE_REFS.log').read_text().splitlines()
            check(len(set(x for x in matrix if x.startswith('RETURN12 '))) == 400
                  and matrix[-1] == "TOTAL 400 {'control': 80, 'retained': 320} unexpected 0", 'matrix')
            check(len(set(x for x in refs if x.startswith('REF '))) == 248
                  and refs[-1].startswith('PASS 248 pinned module reference checks'), 'pinned references')
            host = (folder/'FULL_HOST.log').read_text()
            for word in ('PASS TL13 44 sessions','PASS TL13 clock revocation','PASS TL13 patched DrawingEngine',
                         'PASS TL13 RCS: 374','PASS TL13 RCS: 504','PASS TL11 812','PASS TL12 624',
                         'PASS TL14 host scroll 81 shifts','PASS TL14 host front order 90/270'):
                check(word in host, word)
            print('HOST 400/400 return 248/248 module references Full Host passed')
        if manifest == 'PLAYER.sha256':
            check({p.name for p in listed} == {'MediaPlayer','MediaPlayer-source.tar.gz','PLAYER-SOURCES.sha256'},
                  'player receipt')
        print('MANIFEST', manifest, len(listed))
    prefix = 'src/apps/mediaplayer/media_node_framework/'
    sources = {prefix+p for p in ('NodeManager.cpp', 'video/VideoConsumer.cpp', 'video/VideoConsumer.h',
                                  'video/VideoProducer.cpp', 'video/Run002PresentWindow.h')}
    if n >= 9:
        sources.add(prefix+'NodeManager.h')
        sources.add(prefix+'PlaybackManager.cpp')
    count = len(sources)
    with tarfile.open(media/'MediaPlayer-source.tar.gz', 'r:gz') as t:
        check(len(t.getnames()) == len(set(t.getnames())) and 'License.md' in t.getnames() and
              any('Be Sample Code' in p for p in t.getnames()), 'player sources or licenses')
        for line in (media/'PLAYER-SOURCES.sha256').read_text().splitlines():
            h, name = line.split('  ')
            sources.remove(name)
            item = t.getmember(name)
            check(item.isfile() and item.size < 2**20, 'source member')
            data = t.extractfile(item).read()
            check(hashlib.sha256(data).hexdigest() == h, 'source digest')
            if name.endswith('/Run002PresentWindow.h'):
                check(data == (src/'experiments/run002/media/Run002PresentWindow.h').read_bytes(),
                      'player source differs from Git')
        check(not sources, 'missing player sources')
    print(f'MEDIAPLAYER_SOURCES_BOUND={count}')


if __name__ == '__main__':
    check(sys.argv[4] in ('live', 'components'), 'mode')
    prepare(*map(Path, sys.argv[1:4]), sys.argv[4] == 'components')
