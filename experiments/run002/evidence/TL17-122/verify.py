#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reconstruct the original ZIP and check the artifacts without a boot."""
from pathlib import Path, PurePosixPath
import hashlib, json, os, re, runpy, shutil, subprocess as sp, sys, tempfile, zipfile

root = Path(__file__).resolve().parents[1]
ci = root/'ci'
os.environ.update(LC_ALL='C', PYTHONDONTWRITEBYTECODE='1')
sys.dont_write_bytecode = True

def check(ok, label):
    if not ok:
        raise ValueError(label)

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def members(archive):
    names=archive.namelist()
    check(len(names)==len(set(names)), 'duplicate archive member')
    for name in names:
        check(not PurePosixPath(name).is_absolute() and '..' not in PurePosixPath(name).parts, 'path')
    check(archive.testzip() is None, 'ZIP CRC')

def step(*args, cwd=None):
    sp.run(args, cwd=cwd, check=True)

def artifact(path, record):
    check(path.stat().st_size==record['size_in_bytes'] and
          'sha256:'+digest(path)==record['digest'], path.name)
    print('PASS GitHub artifact',record['id'],record['name'],record['digest'],flush=True)

def main(disk, work, m):
    rev, tree = m['build'], m['tree']
    run, attempt = str(m['pipeline']), str(m['attempt'])
    check(re.fullmatch('[a-f0-9]{40}', rev) and rev!='0'*40, 'invalid BUILD')
    check(disk.stat().st_size==m['iso_size'] and digest(disk)==m['iso_sha256'], 'ISO digest')
    print('PASS ISO',m['iso_size'],m['iso_sha256'],flush=True)
    live=work/'live.zip'
    with live.open('xb') as f:
        for path in (ci/'live.prefix', disk, ci/'live.suffix'):
            with path.open('rb') as s:
                shutil.copyfileobj(s, f, 1<<20)
    source=work/'source'
    source.mkdir()
    step('tar','-xzf',root/'build-source.tar.gz','-C',source)
    step('git','init','-q',source)
    step('git','-c','core.filemode=true','-c','core.autocrlf=false','add','-f','-A','.',cwd=source)
    check(sp.check_output(['git','write-tree'],cwd=source,text=True).strip()==tree, 'git tree')
    check(sp.check_output(['git','ls-files','-s'],cwd=source)==(root/'history/build.git').read_bytes(),
          'git index')
    print('PASS source tree', tree,flush=True)
    for name,path in [('live',live),('diagnostics',ci/'diagnostics.zip'),
                      ('components',ci/'components.zip'),('window',ci/'window.zip')]:
        record=m['artifacts'][name]
        job=record['workflow_run']
        check(job['head_sha']==rev and job['head_branch']=='fix/intel-extreme-n150'
              and job['id']==(m['window_run'] if name=='window' else m['pipeline']), 'foreign run')
        artifact(path,record)
        if name in ('window','components'):
            with zipfile.ZipFile(path) as a:
                members(a)
                a.extractall(work/name)
    d=source/'experiments/run002'
    media=d/'boot/media'
    check((work/'components/source.txt').read_text().splitlines()==[
        'CANDIDATE='+rev,'TREE='+tree,'RUN_ID='+run,'ATTEMPT='+attempt], 'component provenance')
    check((work/'window/source.txt').read_text().splitlines()==[
        'SHA='+rev,'TREE='+tree,'RUN='+str(m['window_run']),'ATTEMPT='+str(m['window_attempt'])], 'window provenance')
    py=(sys.executable,'-B')
    for folder in ('window','window/clips'):
        step('sha256sum','-c','--quiet','SHA256SUMS',cwd=work/folder)
    step(*py,d/'research/tl17-window/audit-frames.py',work/'window/gl.csv','--controls')
    step(*py,d/'integration/review-components.py',work/'components',rev,tree)
    step(*py,d/'evidence/TL17-BB/review-live.py',disk,live,ci/'diagnostics.zip',source,rev,run,
         '--tree',tree,'--attempt',attempt)
    with zipfile.ZipFile(ci/'diagnostics.zip') as archive:
        members(archive)
        sys.path.insert(0,str(media))
        import guest_probes
        secondary=archive.read('USER-QEMU-PROBES.txt')
        guest_probes.validate(secondary,rev)
        check('REPORT_SHA256='+hashlib.sha256(secondary).hexdigest() in
              archive.read('USER-QEMU-VERIFY.log').decode(), 'secondary QEMU digest')
        fn=runpy.run_path(str(d/'boot/verify-guest-report-bcs0.py'))['verify']
        check(fn(archive.read('USER-QEMU-GUEST-REPORT.txt').decode('ascii'),rev),'secondary QEMU')
        manifest=work/'VA-STAGED.json'
        manifest.write_bytes(archive.read(manifest.name))
    components=work/'components/native-components'
    step(*py,media/'private_va.py','verify',components,rev,disk,manifest)
    step(*py,media/'query_elf.py',components,rev,'--iso',disk)
    print('PASS exact ZIP, both foreign guest sessions, CPU surfaces, areas, VA links and Iris refusal')
    print('PHYSICAL_GPU=NOT_RUN INSTALL=NOT_RUN')

if __name__=='__main__':
    check(len(sys.argv)==2,'usage: python3 -B tools/verify.py /path/to/Live.iso')
    step('sha256sum','--quiet','-c','SHA256SUMS',cwd=root)
    with tempfile.TemporaryDirectory() as work:
        main(Path(sys.argv[1]).resolve(strict=True), Path(work), json.loads((root/'build.json').read_text()))
