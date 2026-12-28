#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline verification of original TL16 components. Trusted local Git repo and Actions metadata."""
import hashlib
import json
from pathlib import Path
import subprocess as sp
import sys
import tarfile
import zipfile

PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
BRANCH = 'fix/intel-extreme-n150'
BASE = '85d560de8085e3ed60722968228dd74438a4fa63'
PROJECT = 'Cadiocto/Haiku-GPU'

def check(ok, msg):
    if not ok:
        raise ValueError(msg)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def fields(path):
    return dict(x.split('=', 1) for x in path.read_text().splitlines() if '=' in x)

def metadata(repo, run, jobs, artifacts, folder):
    sha, rid, attempt = run['head_sha'], run['id'], run['run_attempt']
    check(len(sha)==40 and all(c in 'abcdef0123456789' for c in sha) and run['repository']['full_name']==PROJECT, 'repository')
    check(run['head_branch']==BRANCH and run['event']=='push' and run['name']=='N150 isolated native components'
          and run['path']=='.github/workflows/n150-components.yml', 'branch or workflow')
    sp.run(['git','-C',repo,'merge-base','--is-ancestor',BASE,sha],check=True)
    tree = sp.check_output(['git','-C',repo,'rev-parse',sha+'^{tree}'],text=True).strip()
    check(run['head_commit']['tree_id']==tree and run['head_commit']['id']==sha, 'tree')
    check(jobs['total_count']==artifacts['total_count']==1, 'jobs or artifacts')
    job, = jobs['jobs']
    a, = artifacts['artifacts']
    for obj in [job,run]:
        check(obj['status']=='completed' and obj['conclusion']=='success' and obj['head_sha']==sha
              and obj['run_attempt']==attempt and obj['head_branch']==BRANCH, 'attempt')
    check(job['run_id']==rid and job['name']=='native-components'
          and all(x['conclusion']=='success' for x in job['steps'])
          and sum(x['name']=='Compile isolated components without boot or packaging' for x in job['steps'])==1,
          'native job')
    check(a['workflow_run']['id']==rid and a['workflow_run']['head_sha']==sha and not a['expired']
          and a['name']==f"N150-native-components-{run['run_number']}", 'receipt')
    archive = folder/'components.zip'
    check(a['size_in_bytes']==archive.stat().st_size
          and a['digest']=='sha256:'+digest(archive.read_bytes()),'archive mismatch')
    print('BUILD',sha,tree,'run',rid,'attempt',attempt,'job',job['id'],'artifact',a['id'],a['digest'])
    return sha, tree, rid, attempt

def manifest(root, file, read=None):
    rows = (root/file).read_text().splitlines()
    seen = set()
    for line in rows:
        h, name = line.split('  ',1)
        p = Path(name)
        check(not p.is_absolute() and '..' not in p.parts and name not in seen and str(p)==name, name)
        seen.add(name)
        data = (root/p).read_bytes() if read is None else read(name)
        check(h==digest(data),name)
    check(seen,file)
    print(file,len(seen))

def verify(repo, folder, out):
    run,jobs,arts = [json.loads((folder/(s+'.json')).read_text()) for s in ('run','jobs','artifacts')]
    sha,tree,rid,attempt = metadata(repo, run, jobs, arts, folder)
    out.mkdir()
    with zipfile.ZipFile(folder/'components.zip') as archive:
        names=archive.namelist()
        check(len(names)==len(set(names)) and sum(z.file_size for z in archive.infolist())<1024**3, 'inventory')
        for n in names:
            check(not Path(n).is_absolute() and '..' not in Path(n).parts and '\\' not in n, 'path')
        archive.extractall(out/'payload')
    root=out/'payload'/'native-components'
    check(fields(root.parent/'source.txt')==dict(CANDIDATE=sha,TREE=tree,RUN_ID=str(rid),ATTEMPT=str(attempt)), 'input')
    b=fields(root/'BUILD.txt')
    for k,v in dict(CANDIDATE_SHA=sha,RENKUOS_REQUIRED=PIN,RENKUOS_SOURCE_SHA=PIN,
                    RENKUOS_WORKTREE='clean',IMAGE='EXCLUDED',HARDWARE='UNTESTED',TARGET_PROGRAMS_EXECUTED='0',
                    NATIVE_MEDIA_LINK='PASS',EXIT_CODE='0',NATIVE_COMPONENTS='PASS').items():
        check(b.get(k)==v,k)
    check(fields(root/'HOST.txt')==dict.fromkeys('TL12_RETURN_EXTRA MODULE_REFS SURFACE_HOST DESKTOP_PINNED M2_BOOT FULL_HOST'.split(),'0'), 'host')
    for n in ['HOST.sha256','OUTPUTS.sha256']:
        manifest(root,n)
    media=root/'media'
    for n in ['STREAMS.sha256','MEDIA.sha256','PLAYER.sha256']:
        manifest(media,n)
    with tarfile.open(media/'MediaPlayer-source.tar.gz') as tar:
        manifest(media,'PLAYER-SOURCES.sha256',lambda n:tar.extractfile(n).read())
    check(fields(media/'inputs.txt')=={'intel/libva':'217da1c28336d6a7e9c0c4cb8f1c303968a675f1',
          'FFmpeg/FFmpeg':'a44ab44236a99ae26594fb3e14fe0c956210673d'}, 'media pins')
    sub='experiments/run002'
    with sp.Popen(['git','-C',repo,'archive',sha,sub],stdout=sp.PIPE) as proc:
        with tarfile.open(fileobj=proc.stdout,mode='r|') as src:
            src.extractall(out/'source',filter='data')
        check(proc.wait()==0,'git archive')
    base=out/'source'/sub
    integ=base/'integration'
    def py(script,*args):
        return sp.check_output([sys.executable,'-B',script,*args],text=True)
    sys.dont_write_bytecode=True
    sys.path.insert(0,str(integ))
    import stage
    checks=Path(__file__).resolve().parent
    check((root/'STAGED.sha256').read_bytes()==(checks/'LOCAL-STAGED.sha256').read_bytes(),
          'local and CI source inventories differ')
    inputs=stage.sources()
    staged={name:h for h,name in (row.split('  ',1) for row in (root/'STAGED.sha256').read_text().splitlines())}
    for path,source in inputs.items():
        check(staged[str(path)]==digest(source.read_bytes()),path)
    print('STAGED direct sources',len(inputs),'total with patched OS',len(staged))
    print(py(integ/'verify.py',root,out/'verified'),end='')
    check((root/'OUTPUTS.sha256').read_bytes()==(out/'verified'/'OUTPUTS.sha256').read_bytes(),'outputs')
    check(py(integ/'verify-media.py',media,'--player')==(media/'verify.txt').read_text(),'media recheck')
    streams=py(integ/'check-streams.py',media/'va-playback-host.log')
    check(streams==(media/'va-streams.txt').read_text(),'streams')
    print(streams,end='')
    print(py(checks/'edges16.py',root),end='')
    print('COMPONENTS_VERIFIED HOST_AND_ELF_ONLY TARGET_EXECUTION=0')

if __name__=='__main__':
    verify(*(Path(arg).resolve() for arg in sys.argv[1:]))
