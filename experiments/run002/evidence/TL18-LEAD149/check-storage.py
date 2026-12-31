#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check proposed CPU capture policy on #149. Does not build Mesa or submit jobs."""
import ast
import itertools
from pathlib import Path
import shutil
import subprocess as sp
import sys
import tempfile

repo = Path(sys.argv[1]).resolve()
patch = Path(__file__).with_name('iris-storage.patch').resolve()
base = Path('experiments/run002/research/tl18-iris')

def require(value):
    if not value:
        raise ValueError('capture policy mismatch')

def cases(path):
    text = path.read_text()
    sp.run(['bash','-n',str(path)],check=True)
    loop = text[text.index('    for policy in '):text.index('                trace="$out/$stem.txt"')]
    loop += '                echo "$stem $flags ${extra[*]}"\n            done\n        done\n    done\n'
    rows = sp.check_output(['bash','-eu','-c',loop],text=True).splitlines()
    out = {r.split()[0]:r.split()[1:] for r in rows}
    require(len(rows)==len(out))
    return out

with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    d = root/base
    d.mkdir(parents=True)
    for f in ('prepare.py','server-series.sh'):
        shutil.copyfile(repo/base/f,d/f)
    old = cases(d/'server-series.sh')
    sp.run(['git','apply','--check',str(patch)],cwd=root,check=True)
    sp.run(['git','apply',str(patch)],cwd=root,check=True)
    new = cases(d/'server-series.sh')
    require(len(old)==20 and len(new)==24 and all(new[k]==v for k,v in old.items()))
    for scene,seed in itertools.product(('draw','texture'),(1,17)):
        k = f'server16-storage-renew-{scene}-{seed}'
        require(new[k]==['noccs,nofc']+(['N150_SECOND_CONTEXT=1'] if seed==17 else [])+
                ['N150_STORAGE_RENEW=1','N150_SEPARATE_IMAGES=1','N150_RENEW_UPLOADS=1'])
    source = (d/'prepare.py').read_text()
    ast.parse(source)
    stage = ast.parse((repo/'experiments/run002/rcs/stage-iris.py').read_text())
    guard, = [ast.literal_eval(node.value.func.value).lstrip('\n') for node in stage.body
              if isinstance(node,ast.Assign) and getattr(node.targets[0],'id',None)=='IMAGE_STORAGE_GUARD']
    scope = {'guard':guard}
    exec(source[source.index('fixture_guard = guard.replace'):source.index('code = once(code, guard, fixture_guard)')],scope)
    code = r'''
#include <stdlib.h>
#include <stdio.h>
#define PIPE_TEXTURE_2D 1
#define PIPE_BIND_PROTECTED 2
#define BO_ALLOC_NO_SUBALLOC 4
#define BO_ALLOC_ZEROED 8
int main(int argc,char **argv){
  if(argc!=4) return 2;
  struct info {int pci_device_id;} dev={atoi(argv[1])};
  struct device {struct info *devinfo;} obj={&dev},*screen=&obj;
  struct image {int target,bind;} img={atoi(argv[2]),atoi(argv[3])},*templ=&img;
  int flags=0;
''' + scope['fixture_guard'] + '''
  printf("%d",flags);
}
'''
    src = root/'guard.c'
    exe = root/'guard'
    src.write_text(code)
    sp.run(['cc','-Wall','-Wextra','-Werror','-std=c11',str(src),'-o',str(exe)],check=True)
    count=0
    for vals in itertools.product((False,True),repeat=8):
        sep,cold,steady,server,stub,dev,target,protected = vals
        keys = ['N150_SEPARATE_IMAGES','N150_COLD_SERIES','N150_STORAGE_RENEW',
                'N150_SERVER16','INTEL_STUB_GPU_DEVICE_ID']
        env = {k:'1' for k,v in zip(keys,vals) if v}
        flags = sp.check_output([exe,str(0x46d4 if dev else 0),str(int(target)),
                                 str(2*int(protected))],env=env,text=True)
        expect = sep and (cold or steady) and server and stub and dev and target and not protected
        require(int(flags)==(12 if expect else 0))
        count+=1
    print('PATCH_CHECK=PASS preserved=20 new=4 allocation_guard_cases='+str(count))
    print('BASH_POLICY_AND_C_PREDICATE_ONLY MESA_BUILD=NOT_RUN NEW_TRACE=NOT_RUN GPU=NOT_RUN')
