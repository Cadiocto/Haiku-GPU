#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect reachable call sites in the compiled TL12 implementation.
No execution, no MMIO. Callback offsets do not establish runtime identity.
"""
import runpy,sys,zipfile,tempfile,hashlib
from pathlib import Path
assert __debug__
audit=runpy.run_path(str(Path(__file__).with_name('run002_native_stack.py')))
prefix='n150_copy::'
def check(g,p,fixture):
    sites=[]
    def verify(ok,label):
        if not ok: raise ValueError(label)
    def edge(module,caller,callee):
        source=audit['symbol'](module,prefix+caller)
        target=audit['symbol'](module,prefix+callee)
        if not fixture and callee=='NativeGpuMmio::preimage':
            target+=' [clone .part.0]'
            verify(target in module,'missing native preimage body')
        hits=[e for e in module[source]['calls'] if e[1]==target]
        verify(hits,caller+' -> '+callee)
        for pc,to,depth,tail,kind in hits:
            sites.append((caller,pc,callee,kind))
    def slot(module,caller,offset,n):
        hits=sorted((pc,arg) for pc,_,tail,arg in module[caller]['indirect']
                    if not tail and arg.endswith(f'+0x{offset:x}]'))
        verify(len(hits)==n,(caller,offset,hits))
        for pc,arg in hits:
            sites.append((caller.split('(')[0],pc,arg,'indirect'))
        return [r[0] for r in hits]
    proof,confirm,stopped,start,held,park=audit['return_entries'](g,p)
    callback,=[name for name,f in g.items()
               if 'NativeCopyController::makePlatform(' in name
               and any(e[1]==proof for e in f['calls'])]
    def calls(name):
        return [e[0] for e in g[callback]['calls'] if e[1]==name]
    a,=calls(proof)
    b,=calls(confirm)
    active,=slot(g,callback,0xb0,1)
    stopped_slot,=slot(g,callback,0xb8,1)
    verify(a<active<stopped_slot<b,'retirement callback instruction order')
    sites.extend([('return callback',a,'returnProof','resolved'),('return callback',b,'confirmPark','resolved')])
    call,=slot(g,start,0x60,1)
    after=slot(g,start,0x50,2)
    verify(call<min(after),'return park and parked checks')
    slot(g,held,0x50,1)
    for caller,callee in (
        ('NativeGpuMmio::releaseReady','NativeGpuMmio::preimage'),
        ('NativeGpuMmio::returnStopped','NativeGpuMmio::preimage'),
        ('NativeGpuMmio::pteReady','NativeGpuMmio::preimage'),
        ('NativeGpuMmio::ioWrite','NativeGpuMmio::pteReady'),
        ('NativeGpuMmio::ioInvalidate','NativeGpuMmio::pteReady'),
        ('NativeTranslatedDma::drop','NativeTranslatedDma::restoreMapping'),
        ('NativeGpuMmio::confirmPark','NativeGpuMmio::returnStopped'),
        ('NativeGpuMmio::restore','NativeGpuMmio::returnStopped'),
        ('NativeGpuMmio::detachEngine','NativeGpuMmio::returnStopped'),
        ('NativeGpuMmio::returnProof','NativeGpuMmio::stagedIntact'),
        ('NativeTranslatedDma::beginReturn','NativeTranslatedDma::verify'),
        ('NativeTranslatedDma::returnHeld','NativeTranslatedDma::verify'),
        ('NativeTranslatedDma::restoreMapping','NativeTranslatedDma::returnHeld'),
        ('NativeGpuMmio::restore','GgttReservation::restore'),
        ('CopyJob::poll','CopyJob::cleanup')):
        edge(g,caller,callee)
    for caller,callee in (('begin','stop'),('begin','held'),('held','quiescent'),
                          ('finish','stop'),('finish','quiescent')):
        edge(p,'NativeEnginePark::'+caller,'NativeEnginePark::'+callee)
    restore=audit['symbol'](g,prefix+'NativeTranslatedDma::restoreMapping')
    park_forward=audit['symbol'](p,'(anonymous namespace)::park')
    for leaf in ('saveOriginal','sealReturn'):
        name=audit['symbol'](p,prefix+'NativeEnginePark::'+leaf)
        call,=[e for e in p[park_forward]['calls'] if e[1]==name]
        verify(name.endswith('(unsigned long)'),leaf+' epoch')
        sites.append(('park',call[0],name,call[-1]))
    slot(g,restore,0x60,2)
    slot(g,restore,0x50,2)
    slot(g,restore,0x68,1)
    verify(len([e for e in g[restore]['calls'] if e[1]==held])==2,
           'returnHeld before and after SealReturn')
    if fixture:
        edge(p,'NativeEnginePark::sealReturn','NativeEnginePark::held')
        edge(p,'NativeEnginePark::sealReturn','NativeEnginePark::original')
        edge(p,'NativeEnginePark::finish','NativeEnginePark::held')
    else:
        edge(g,'NativeGpuMmio::preimage','NativeGpuMmio::preimage')
        for leaf in ('safe','quiescent','original'):
            edge(p,'NativeEnginePark::sealReturn','NativeEnginePark::'+leaf)
        edge(p,'NativeEnginePark::finish','NativeEnginePark::safe')
        edge(g,'NativeTranslatedDma::restoreMapping','VtdRegisterLease::restore')
    return sites

def verify(folder,fixture):
    modules=[]
    for index in (0,3):
        path=folder/audit['NAMES'][index]
        print(path.name,hashlib.sha256(path.read_bytes()).hexdigest())
        modules.append(audit['inspect'](path))
    sites=check(*modules,fixture)
    edges=runpy.run_path(str(Path(__file__).with_name('boot-edges.py')))
    g,p=(edges['Elf'](folder/audit['NAMES'][i]) for i in (0,3))
    seal=edges['fixture_seal' if fixture else 'live_seal'](g,p)
    print('TL12_SEAL_PATH_SITES',len(seal))
    if not fixture:
        inline=edges['live_finish'](p)
        print('TL12_INLINE_FINISH_SITES',len(inline))
    for caller,pc,target,kind in sites: print(caller,hex(pc),kind,target)
    print('TL12_RETURN_ELF_SITES',len(sites),'HOST_FIXTURE' if fixture else 'NATIVE_STATIC_ONLY')
if __name__=='__main__':
    if sys.argv[1]=='--fixture': verify(Path(sys.argv[2]),True)
    else:
        with tempfile.TemporaryDirectory() as td, zipfile.ZipFile(sys.argv[1]) as archive:
            folder=Path(td)
            for i in (0,3):
                name=audit['NAMES'][i]
                if archive.namelist().count('native/'+name)!=1:
                    raise ValueError('missing or duplicate object '+name)
                (folder/name).write_bytes(archive.read('native/'+name))
            verify(folder,False)
