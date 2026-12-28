#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Restore only the recovered TL18 patch into a clean checkout. Never pushes."""
from pathlib import Path
import hashlib, lzma, os, subprocess as sp, sys, tempfile

here = Path(__file__).resolve().parent
def check(value, msg):
    if not value:
        raise SystemExit(msg)
def run(*args, data=None):
    return sp.check_output(['git', *args],cwd=root,input=data)

if len(sys.argv)!=2:
    raise SystemExit('usage: python3 -B recover.py CLEAN_PROJECT_DIR')
root = Path(sys.argv[1]).resolve(strict=True)
check((root/'AGENTS.md').is_file() and (root/'experiments/run002').is_dir(), 'use project root')
manifest = (here/'wip.index').read_text().splitlines()
files={}
for row in manifest:
    header, path=row.split('\t')
    mode, oid, stage=header.split()
    check(stage=='0' and mode in ('100644','100755') and not Path(path).is_absolute()
          and '..' not in Path(path).parts and '.git' not in Path(path).parts, 'bad path')
    files[path]=(mode,oid)
check(len(files)==len(manifest)==27,'expected 27 paths')
def exact():
    for name,(mode,oid) in files.items():
        path=root/name
        if not path.is_file() or path.is_symlink(): return False
        b=path.read_bytes()
        if hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()!=oid: return False
        if bool(path.stat().st_mode & 0o111)!=(mode=='100755'): return False
    return True
if exact():
    print('ALREADY RESTORED 27/27. No changes.')
    sys.exit(0)
patch=lzma.decompress((here/'wip.patch.xz').read_bytes())
check(hashlib.sha256(patch).hexdigest()=='7b9a264683df0b856d73ae091a041959f2b795af4c87f099d508331c30a37d2e','bad patch SHA')
if (root/'.git').exists():
    check(Path(run('rev-parse','--show-toplevel').decode().strip()).resolve()==root,'use checkout root')
    check(not run('status','--porcelain','--untracked-files=normal'),'dirty checkout, preserve work first')
    # A GitHub commit was mirrored under a different local commit ID. Compare
    # actual files and their modes. Never use a mirror commit as a remote parent.
else:
    check(not (root.parent/'.git').exists(),'use an isolated directory')
# Do not partially apply the old recovery onto a divergent tree.
for row in (here/'before.index').read_text().splitlines():
    header, name=row.split('\t')
    mode, oid, stage=header.split()
    path=root/name
    check(path.is_file() and not path.is_symlink() and run('hash-object','--',name).decode().strip()==oid
          and bool(path.stat().st_mode & 0o111)==(mode=='100755'),'baseline changed: '+name)
    check(name in files,'unexpected path')
# Non-repository exports are used only in an empty, isolated working directory.
with tempfile.TemporaryDirectory() as td:
    if not (root/'.git').exists():
        os.environ['GIT_DIR']=str(Path(td)/'git')
        os.environ['GIT_WORK_TREE']=str(root)
        run('init','-q')
    run('apply','--check','--whitespace=nowarn','-',data=patch)
    run('apply','--whitespace=nowarn','-',data=patch)
check(exact(),'postimage mismatch: inspect file contents and executable bits')
print('RESTORED 27/27 exact Git blobs and modes. Incomplete draft. No commit, build or hardware access.')
