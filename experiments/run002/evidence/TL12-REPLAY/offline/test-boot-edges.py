#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Negative parser fixtures on disassembled text. Never modify/load target code."""
import contextlib
import io
from pathlib import Path
import runpy
import sys
import struct
from unittest.mock import patch

edges = runpy.run_path(str(Path(__file__).with_name('boot-edges.py')))
elf = edges['Elf']
dis = elf.dis
if not __debug__:
    sys.exit('Run without -O')


def check_display_negatives(root):
    display = elf(root/'intel_extreme_n150_candidate')
    target = 'device_open'
    rows = list(dis(display, target))
    with contextlib.redirect_stdout(io.StringIO()):
        at = edges['check_display'](display)
    bad = [
        ('entry',719,'nop'),
        ('invalid-SID path',at['invalid'],'nop'),
        ('invalid-SID log',578,'nop'),
        ('attempt latch',555,'nop'),
        ('first valid length',564,'nop'),
        ('second valid length',731,'nop'),
        ('prefix',674,'nop'),
        ('arg',at['enter']-1,'mov %r14,%rsi'),
        ('compare',811,'nop'),
        ('length',814,'cmp $0x2a,%rax'),
        ('tag',at['enter'],'nop'),
        ('refusal',at['denied'],'nop'),
        ('logger',at['log'],'nop'),
        ('callback',at['callback'],'call *0x20(%rax)'),
        ('return',at['puts'][0],'nop'),
        ('module',at['get'],'nop'),
    ]
    for label, index, changed in bad:
        assert rows[index] != changed
        def mutate(self, name):
            copy = list(dis(self, name))
            if self.path.name == display.path.name and name == target:
                copy[index] = changed
            return copy
        with patch.object(elf, 'dis', mutate), contextlib.redirect_stdout(io.StringIO()):
            try:
                edges['check_display'](display)
            except ValueError as ex:
                refusal = str(ex)
            else:
                raise RuntimeError('false positive '+label)
        print('REJECTED disassembly fixture',label,refusal)
    print(f'BOOT_EDGES_NEGATIVE={len(bad)}/{len(bad)}')


def reject(label, check, *args):
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            check(*args)
        except ValueError as ex:
            refusal = str(ex)
        else:
            raise RuntimeError('false positive '+label)
    print('REJECTED', label, refusal)


def check_table_negatives(kernel, provider, platform, fixture):
    table, size = kernel.symbol(edges['NS']+'sGgttService')
    ptr = kernel.ptr
    fields = list(struct.unpack('<II8Q', ptr(table,size)))
    assert fields[:3]==[4,72,0]
    cases = [('legacy-v3',0,3), ('legacy-size',1,64), ('permit',2,fields[3])]
    for i, name in enumerate(('map','bind','allocate','control','attach','detach','takeover'),3):
        cases.append(('wrong-'+name,i,fields[3+(i-2)%7]))
    for label,i,replacement in cases:
        def change(va,length,flags=4):
            if (va,length) == (table,size):
                return struct.pack('<II8Q', *fields[:i],replacement,*fields[i+1:])
            return ptr(va,length,flags)
        with patch.object(kernel,'ptr',change):
            reject('service '+label, edges['verify_kernel'], kernel, fixture)
    count = len(cases)
    base = provider.symbol(edges['ANON']+'kWindows')[0]
    for obj, slot, label, check, args in (
            *((provider, base+i*8, fn, edges['provider'], (provider,fixture))
              for i,fn in enumerate(edges['WINDOWS'])),
            (provider,provider.symbol('gN150VendorProfile')[0]+24,
             'profile',edges['platform_chain'],(provider,platform,fixture)),
            (platform,platform.symbol(edges['ANON']+'sContract')[0]+56,
             'translation',edges['platform_chain'],(provider,platform,fixture)),
            (platform,platform.symbol('modules')[0],
             'contract',edges['platform_chain'],(provider,platform,fixture))):
        relative = obj.relative
        assert relative(slot)!=0
        with patch.object(obj,'relative',lambda va:0 if va==slot else relative(va)):
            reject('relocation '+label,check,*args)
        count += 1
    print(f'GGTT_V4_TABLE_NEGATIVE={count}/{count}')


def check_contract_versions(m,p,fixture):
    # Modify only local in-memory copies, including duplicate old/new names.
    profile,contract = edges['PROFILE'],edges['CONTRACT']
    old_profile = profile[:-2]+b'4\0'
    old_contract = contract[:-2]+b'5\0'
    checks = [
        ('profile-old',m,profile,old_profile),
        ('client-old',m,contract,old_contract),
        ('provider-old',p,contract,old_contract),
        ('profile-plus-old',m,None,old_profile),
        ('client-plus-old',m,None,old_contract),
        ('provider-plus-old',p,None,old_contract)]
    for label,obj,before,after in checks:
        assert after not in obj.raw
        if before is not None:
            assert before in obj.raw and len(before)==len(after)
        data = obj.raw.replace(before,after) if before else obj.raw+after
        with patch.object(obj,'raw',data):
            reject('contract '+label,edges['platform_chain'],m,p,fixture)
    print(f'TL12_CONTRACT_NEGATIVE={len(checks)}/{len(checks)}')


def check_legacy(k,m,p,o):
    count = 0
    for obj in (k,m,p,o):
        assert obj.has(edges['GATE'])
        for stale in edges['LEGACY']:
            with patch.object(Path,'read_bytes',return_value=obj.raw.replace(edges['GATE'],stale)):
                reject(obj.path.name+' stale item '+repr(stale),elf,obj.path)
            count += 1
    print(f'GGTT_V4_LEGACY_NEGATIVE={count}/{count}')


def check_mutations(k,m,p,o,fixture):
    # Input ELFs are read-only. Mutations touch just this process's decoded rows.
    seen, groups = set(), set()
    changed_abi = 0
    for group,check,args in edges['verification_groups'](k,m,p,o,fixture):
        with contextlib.redirect_stdout(io.StringIO()):
            cases = check(*args)
        if check is edges['gate_client']:
            guards = [(obj,fn,i) for obj,fn,i,_ in cases
                      if obj.cache[fn][i]=='cmpl $0x4,(%rax)']
            assert len(guards)==1, group
            obj,fn,i = guards[0]
            for delta,old,new in ((0,'0x4,','0x3,'),(2,'0x48,','0x40,'),(-2,'0x48,','0x40,')):
                before = obj.cache[fn][i+delta]
                assert old in before
                try:
                    obj.cache[fn][i+delta] = before.replace(old,new)
                    reject(f'legacy guard {group} {delta}',check,*args)
                    changed_abi += 1
                finally:
                    obj.cache[fn][i+delta] = before
        groups.add(group)
        for obj,fn,at,label in cases:
            if (obj,fn,at) in seen:
                continue
            seen.add((obj,fn,at))
            previous = obj.cache[fn][at]
            assert previous != 'nop'
            try:
                obj.cache[fn][at] = 'nop'
                reject(label, check, *args)
            finally:
                obj.cache[fn][at] = previous
    assert groups == {'screenLocked','offerWindows','mapWindow','detachWindow',
                      'ticketControl','park','provider','platform_chain','takeover',
                      'issued_clock','ticket_proof','vendor_clock','mmio_clock','confirm_clock'}
    assert changed_abi==18 and len(seen)==(913 if fixture else 2103)
    print(f'GGTT_V4_CLIENT_ABI_NEGATIVE={changed_abi}/{changed_abi}')
    print(f'GGTT_V4_INSTRUCTION_NEGATIVE={len(seen)}/{len(seen)}')


if __name__ == '__main__':
    fixture = sys.argv[1:2]==['--host-fixture']
    if len(sys.argv)!=2+fixture:
        sys.exit('usage: test-boot-edges.py [--host-fixture] DIRECTORY_WITH_KERNEL_AND_NATIVE_ELFS')
    root = Path(sys.argv[-1])
    with contextlib.redirect_stdout(io.StringIO()):
        edges['verify'](root,fixture)
    if not fixture:
        check_display_negatives(root)
    k,m,p,o = (elf(root/name) for name in ('kernel_x86_64','n150_offscreen_review',
                          'n150_platform_46d4_contract','n150_display_owner'))
    check_table_negatives(k,m,p,fixture)
    check_contract_versions(m,p,fixture)
    check_mutations(k,m,p,o,fixture)
    check_legacy(k,m,p,o)
    print('HOST_FIXTURE_NEGATIVE_ONLY=PASS' if fixture else 'BOOT_EDGES_NEGATIVE=PASS STATIC_ONLY')
