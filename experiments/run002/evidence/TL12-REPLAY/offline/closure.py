#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read the BFS volume and resolve dependencies of the boot graphics stack statically."""
import hashlib,mmap,posixpath,re,runpy,subprocess as sp,sys,tempfile
from pathlib import Path
assert __debug__
here=Path(__file__).parent
x=runpy.run_path(str(here/'inspect-image.py'))
BFS,Package,extra=x['BFS'],x['Package'],x['extra']
files={}
with Path(sys.argv[1]).open('rb') as src,mmap.mmap(src.fileno(),0,access=mmap.ACCESS_READ) as raw:
    bfs=BFS(raw)
    node=bfs.root
    for part in ('system','packages'):
        node=bfs.directory(node)[part]
    packages={n:k for n,k in bfs.directory(node).items() if n not in ('.','..')}
    assert len(packages)==26 and all(n.endswith('.hpkg') for n in packages)
    for name,i in sorted(packages.items()):
        blob=bytes(bfs.stream(i))
        pkg=Package(blob)
        print('PACKAGE',name,hashlib.sha256(blob).hexdigest())
        for path,entry in pkg.entries.items():
            if entry.get(1,0)==1:continue
            if path.startswith(('add-ons/kernel/busses/agp_gart/','add-ons/kernel/drivers/','add-ons/kernel/generic/')):
                assert 'busses/agp_gart/' not in path
                leaf=posixpath.basename(path)
                if leaf.startswith('intel_extreme'):assert leaf=='intel_extreme_n150_candidate',path
                assert leaf not in ('n150_render','n150_buffer_lab','i915','xe'),path
            if not (path.startswith('lib/') or path in extra['TARGETS'] or path in
                ('kernel_x86_64','servers/app_server','bin/bash','bin/sleep','bin/mv','bin/finddir','bin/listimage')):continue
            if path in files:raise ValueError('Duplicate provider '+path)
            files[path]=pkg
def resolve(path):
    seen=set()
    while path in files and files[path].entries[path].get(1)==2:
        assert path not in seen
        seen.add(path)
        path=posixpath.normpath(posixpath.join(posixpath.dirname(path),files[path].entries[path][14]))
    assert path in files, path
    return path
media_alias={}
def needed(soname, consumer):
    if consumer.startswith("media/") and soname in media_alias:
        return media_alias[soname]
    if soname.endswith('/kernel.so'):return 'kernel_x86_64'
    return resolve('lib/'+soname)
external={}
def inspect(path):
    raw=external[path] if path in external else files[path].file(path)
    assert raw[:6]==b'\x7fELF\x02\x01',path
    with tempfile.NamedTemporaryFile() as f:
        f.write(raw)
        f.flush()
        defs,imports=set(),set()
        dyn=sp.check_output(['readelf','-dW',f.name],text=True)
        required_files=re.findall(r'\(NEEDED\).*?\[([^]]+)\]',dyn)
        if path=='kernel_x86_64':
            # RenkuOS src/system/kernel/Jamfile links the boot kernel with
            # this build-time object. Require no named undefined symbols.
            assert required_files==['objects/haiku/x86_64/release/system/kernel/linkhack.so']
            print('KERNEL_LINK_INPUT',required_files[0])
            deps=set()
        else:
            deps=set(needed(n, path) for n in required_files)
        table=sp.check_output(['readelf','--dyn-syms','-W',f.name],text=True)
        # GNU ld can preserve unused UND labels in libnetwork. Require
        # only those used by dynamic relocations, identified by ELF index.
        rel=sp.check_output(['readelf','-rW',f.name],text=True)
        used={int(r.split()[1],16)>>32 for r in rel.splitlines()
              if len(r.split())>2 and r.split()[2].startswith('R_X86_64_')}
        for row in table.splitlines():
            cols=row.split()
            if len(cols)<8 or cols[4] not in ('GLOBAL','WEAK','UNIQUE'):continue
            sym=cols[7]
            if cols[6]=='UND':
                assert path!='kernel_x86_64',sym
                if cols[4]!='WEAK' and int(cols[0].rstrip(':')) in used:imports.add(sym)
            elif cols[5] in ('DEFAULT','PROTECTED'):
                defs.add(sym.replace('@@','@'))
                if '@@' in sym:defs.add(sym.split('@')[0])
    assert defs or imports
    return deps,defs,imports
roots=set(extra['TARGETS'])|{'kernel_x86_64','servers/app_server','bin/bash','bin/sleep','bin/mv','bin/finddir','bin/listimage'}
if len(sys.argv)>2:
    # Validate six additional outputs against the original ISO providers
    # without changing its namespace or executing the compiled files.
    import zipfile
    with zipfile.ZipFile(sys.argv[2]) as z:
        prefix='native-components/'
        manifest=z.read(prefix+'OUTPUTS.sha256').decode().splitlines()
        assert len(manifest)==8
        for line in manifest:
            h,fn=line.split('  ')
            data=z.read(prefix+fn)
            assert hashlib.sha256(data).hexdigest()==h
            base=posixpath.basename(fn)
            if base.endswith('.a'):continue
            if base=='app_server':
                assert b'/dev/misc/n150_render' in data
                assert b'/dev/misc/n150_render' not in files['servers/app_server'].file('servers/app_server')
            assert 'external/'+base not in external
            external['external/'+base]=data
        assert set(k.split('/')[1] for k in external)=={'app_server','n150_render','n150_buffer_lab',
             'n150-render-client','n150-buffer-lab-smoke','n150-surface-check'}
        if prefix+'media/MEDIA.sha256' in z.namelist():
            names = {'libva.so.2':'libva.so.2', 'libavutil.so':'libavutil.so.58',
                     'libavcodec.so':'libavcodec.so.60', 'n150-va-worker.so':None,
                     'n150-va-core-smoke':None}
            for line in z.read(prefix+'media/MEDIA.sha256').decode().splitlines():
                h,fn=line.split('  ')
                data=z.read(prefix+'media/'+fn)
                assert hashlib.sha256(data).hexdigest()==h
                expected=names.pop(fn)
                path='media/'+fn
                external[path]=data
                if expected:
                    with tempfile.NamedTemporaryFile() as f:
                        f.write(data)
                        f.flush()
                        dyn=sp.check_output(['readelf','-dW',f.name],text=True)
                        assert re.findall(r'\(SONAME\).*?\[([^]]+)\]',dyn)==[expected]
                    media_alias[expected]=path
                assert not any(posixpath.basename(n) in {fn,expected} for n in files)
            assert not names
            print('MEDIA_EXTERNAL_ONLY',media_alias)
    roots.update(external)
trees={}
todo=set(roots)
while todo:
    p=todo.pop()
    if p in trees:continue
    trees[p]=inspect(p)
    todo.update(trees[p][0])
def transitive(p):
    seen=set()
    todo=set(trees[p][0])
    while todo:
        n=todo.pop()
        if n not in seen:
            seen.add(n)
            todo.update(trees[n][0])
    return seen
count=0
for path in sorted(roots):
    deps,exports,required=trees[path]
    providers=transitive(path)
    # Require strong imports for each complete application scope, e.g.
    # libgcc_s imports libc functions from the same application's libroot.
    scope=providers|{path}
    whole=set().union(*(trees[p][2] for p in scope))
    available=set().union(*(trees[p][1] for p in scope))
    missing=whole-available
    assert path=='kernel_x86_64' or required
    if path.startswith('add-ons/kernel/') or path in ('external/n150_render','external/n150_buffer_lab'):
        assert deps=={'kernel_x86_64'} and required<=trees['kernel_x86_64'][1]
        assert required-(available-trees['kernel_x86_64'][1])
    print('OBJECT',path,'needed',sorted(deps),'closure',len(providers),'strong',len(required),'scope strong',len(whole),'unresolved',sorted(missing)[:10])
    count+=len(missing)
assert not count,count
print('DEPENDENCY_CLOSURE PASS',len(roots),'roots',len(trees),'objects',len(packages),'packages; static only')
