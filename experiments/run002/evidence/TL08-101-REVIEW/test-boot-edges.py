#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Negative parser fixtures on disassembled text. Never modify/load target code."""
import contextlib
import io
from pathlib import Path
import runpy
import sys
from unittest.mock import patch

edges = runpy.run_path(str(Path(__file__).with_name('boot-edges.py')))
elf = edges['Elf']
dis = elf.dis
assert __debug__


def check_display_negatives(root):
    display = elf(root/'intel_extreme_n150_candidate')
    target = 'device_open'
    rows = list(dis(display, target))
    with contextlib.redirect_stdout(io.StringIO()):
        edges['verify'](root)
        at = edges['check_display'](display)
    bad = [
        ('entry',at['get']+19,'nop'),
        ('prefix',at['get']-5,'nop'),
        ('arg',at['enter']-1,'mov %r14,%rsi'),
        ('compare',at['denied']-2,'nop'),
        ('length',at['denied']-7,'cmp $0x2a,%rax'),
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

# Mutate only the decoded host strings, never the input ELF or guest code.
def check_clock_negatives(kernel, provider):
    with contextlib.redirect_stdout(io.StringIO()):
        cases = edges['check_clock'](kernel, provider)
    assert len(cases) == 65 and len({c[3] for c in cases}) == len(cases)
    for obj, fn, at, label in cases:
        previous = obj.cache[fn][at]
        assert previous != 'nop'
        try:
            obj.cache[fn][at] = 'nop'
            with contextlib.redirect_stdout(io.StringIO()):
                edges['check_clock'](kernel, provider)
        except ValueError as ex:
            print('REJECTED clock fixture',label,str(ex))
        else:
            raise RuntimeError('false clock proof '+label)
        finally:
            obj.cache[fn][at] = previous
    print(f'GGTT_V3_CLOCK_NEGATIVE={len(cases)}/{len(cases)}')


def check_versions(kernel, owner, provider):
    table, size = kernel.symbol(edges['NS']+'sGgttService')
    ptr = kernel.ptr
    def legacy(va, length, flags=4):
        data = ptr(va, length, flags)
        if va == table and size == length:
            assert data[:4] == b'\x03\0\0\0'
            return b'\x02\0\0\0' + data[4:]
        return data
    with patch.object(kernel, 'ptr', legacy):
        try:
            edges['verify_kernel'](kernel)
        except ValueError as ex:
            assert 'v3 slot/target' in str(ex)
            print('REJECTED stale service table',ex)
        else:
            raise RuntimeError('v2 table accepted as v3')
    for client, caller, offset in ((owner,'screenLocked',24), (provider,'offerWindows',32),
                                 (provider,'mapWindow',48), (provider,'detachWindow',56),
                                 (provider,'ticketControl',40)):
        name = edges['ANON']+caller
        rows = client.dis(name)
        lookup, = client.lookups(rows, edges['GATE'])
        verify = lookup + 5
        assert rows[verify] == 'cmpl $0x3,(%rax)'
        rows[verify] = 'cmpl $0x2,(%rax)'
        try:
            edges['gate_client'](client,caller,offset)
        except ValueError as ex:
            assert ' ABI' in str(ex)
            print('REJECTED stale client guard',caller,ex)
        else:
            raise RuntimeError('stale client accepted in '+caller)
        finally:
            rows[verify] = 'cmpl $0x3,(%rax)'
    print('GGTT_V3_MIXED_ABI_NEGATIVE=6/6')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('usage: test-boot-edges.py DIRECTORY_WITH_KERNEL_AND_NATIVE_ELFS')
    root = Path(sys.argv[1])
    check_display_negatives(root)
    kernel = elf(root/'kernel_x86_64')
    provider = elf(root/'n150_offscreen_review')
    owner = elf(root/'n150_display_owner')
    check_versions(kernel, owner, provider)
    check_clock_negatives(kernel, provider)
