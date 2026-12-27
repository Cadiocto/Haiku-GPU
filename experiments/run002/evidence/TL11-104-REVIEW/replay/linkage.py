#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06 x86-64 module ABI, relocation targets and reachable in-ELF routes."""
from pathlib import Path
import runpy
import struct
import subprocess as sp
import sys
import tempfile
import zipfile

base = Path(__file__).resolve().parent
stack = runpy.run_path(str(base / 'run002_native_stack.py'))
anon = '(anonymous namespace)::'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_zip(callback, archive):
    with tempfile.TemporaryDirectory() as work, zipfile.ZipFile(archive) as z:
        path = Path(work) / 'n150_offscreen_review'
        key = 'native/' + path.name
        require(z.namelist().count(key) == 1, 'absent or duplicate ' + key)
        path.write_bytes(z.read(key))
        callback(path)


class Module:
    def __init__(self, path):
        self.raw = path.read_bytes()
        eh = struct.unpack_from('<16sHHIQQQIHHHHHH', self.raw)
        require(eh[0][:7] == b'\x7fELF\x02\x01\x01' and eh[1:3] == (3, 62),
                'expected x86-64 ET_DYN module')
        require(eh[9] == 56 and 0 < eh[10] < 65535, 'unexpected program headers')
        self.loads = []
        for i in range(eh[10]):
            kind, flags, off, va, _, n, size, _ = struct.unpack_from(
                '<IIQQQQQQ', self.raw, eh[5] + i*eh[9])
            if kind == 1:
                require(off+n <= len(self.raw) and size >= n, 'ELF segment range')
                self.loads.append((va, off, n, flags))

        self.symbols = {}
        for line in sp.check_output(['nm', '-C', '-S', '--defined-only', path], text=True).splitlines():
            t = line.split(maxsplit=3)
            if len(t) == 4 and t[2] in ('B', 'b', 'D', 'd', 'R', 'r', 'T', 't', 'W', 'w'):
                self.symbols.setdefault(t[3], []).append((int(t[0], 16), int(t[1], 16)))
        self.relocs = {}
        for line in sp.check_output(['readelf', '-rW', path], text=True).splitlines():
            t = line.split()
            if len(t) < 3 or not t[2].startswith('R_X86_64_'):
                continue
            at = int(t[0], 16)
            require(at not in self.relocs, 'multiple relocations at %#x' % at)
            self.relocs[at] = t

        # Use the same CFG, PLT/GOT resolution and cold-fragment merge
        # as the stack checker. Keep PCs, including the reachable LEAs.
        text = sp.check_output(['objdump', '-dzwC', '-M', 'intel', '--no-show-raw-insn', path], text=True)
        self.labels, groups, slots = stack['parse'](text)
        reloc, words = stack['read_image'](path)
        self.funcs = {}
        self.code = {}
        for addr, code in groups.items():
            name = self.labels[addr]
            info = stack['analyse'](addr, code, self.labels, slots, reloc, words)
            self.funcs[name] = info
            self.code[name] = {pc: code[pc] for pc in sorted(info['depths'])}

    def data(self, addr, length, mask=4):
        ranges = [off+addr-va for va, off, n, flags in self.loads
                  if va <= addr and addr+length <= va+n and flags & mask == mask]
        require(len(ranges) == 1, 'unmapped or ambiguous module data/code at %#x' % addr)
        return self.raw[ranges[0]:ranges[0]+length]

    def address(self, name, size=None):
        items = self.symbols.get(name, [])
        # GCC's C1/C2 constructor aliases may demangle to the same name.
        # Only accept them when both the start VA and the exact size agree.
        if name.startswith('n150_copy::CandidateEngineOwner::CandidateEngineOwner('):
            items = list(set(items))
        require(len(items) == 1 and (size is None or items[0][1] == size), 'unique symbol and size ' + name)
        return items[0][0]

    def ptr(self, slot):
        self.data(slot, 8)
        row = self.relocs.get(slot, [])
        require(row and row[2] in ('R_X86_64_64', 'R_X86_64_RELATIVE'),
                'missing or wrong pointer relocation at %#x' % slot)
        if row[2] == 'R_X86_64_64':
            require(len(row) == 7 and row[-2:] == ['+', '0']
                    and self.address(row[4]) == int(row[3], 16), 'invalid resolved module pointer')
        else:
            require(len(row) == 4, 'invalid RELATIVE addend')
        return int(row[3], 16)

    def function(self, stem):
        name = stack['symbol'](self.funcs, stem)
        addr = self.address(name)
        require(self.labels.get(addr) == name, 'wrong function VA ' + name)
        self.data(addr, 1, 5)
        return name

    def edge(self, caller, target):
        source, dest = self.function(caller), self.function(target)
        hits = [(pc, kind, tail) for pc, name, _, tail, kind in self.funcs[source]['calls'] if name == dest]
        require(hits, 'missing reachable edge ' + caller + ' -> ' + target)
        for pc, kind, tail in hits:
            self.data(pc, 1, 5)
            print(f'ELF_EDGE {caller} -> {target} pc={pc:#x} kind={kind} tail={int(tail)}')

    def address_edge(self, caller, target):
        addr = self.address(target)
        hits = [pc for pc, (op, _, rip) in self.code[self.function(caller)].items()
                if op == 'lea' and rip == addr]
        require(hits, 'missing reachable reference ' + caller + ' -> ' + target)
        for pc in hits:
            self.data(pc, 1, 5)
            print(f'ELF_REF {caller} -> {target} pc={pc:#x} address={addr:#x}')


def verify(path):
    m = Module(path)
    table = m.address('modules', 48)
    require(m.data(table+40, 8) == bytes(8) and table+40 not in m.relocs, 'modules terminator')
    entries = [
        ('gN150BootExercise', 40, 1, 'candidate_boot_exercise/v1', 'exerciseOps',
         ['launch()', 'report(n150_candidate_result*)']),
        ('gN150VendorProfile', 32, 0, 'candidate_46d4_profile/v4', 'ops',
         ['qualified(n150_copy::CandidateBootProfile&)']),
        (anon+'sInfo', 32, 0, 'v5', 'ops', ['probe(n150_probe_snapshot*, unsigned long)']),
        ('gN150BootTrace', 32, 0, 'candidate_final_trace/v1', 'traceOps', ['emitFinal()']),
        ('gN150BootSubmission', 32, 0, 'candidate_submission/v1', 'traceOps',
         ['submissionSnapshot(n150_submission_record*)'])]
    chains = stack['chain_sizes'](m.funcs)

    def frame(name):
        size = m.funcs[name]['frame']
        chain, _ = chains[name]
        stack['check_limit'](name, size, stack['FRAME_LIMIT'])
        stack['check_limit'](name, chain)
        print(f'ELF_FRAME={name} frame={size} reachable_elf_chain={chain}')

    ops_targets = set()
    for i, (name, size, flags, suffix, ops, callbacks) in enumerate(entries):
        addr = m.address(name, size)
        m.data(addr, size)
        require(m.ptr(table+8*i) == addr, 'incorrect table order ' + name)
        expected = ('generic/n150_offscreen_review/' + suffix).encode() + b'\0'
        require(m.data(m.ptr(addr), len(expected)) == expected, 'unexpected interface name ' + name)
        require(struct.unpack('<I', m.data(addr+8, 4))[0] == flags and addr+8 not in m.relocs,
                'module flags ' + name)
        op_addr = m.ptr(addr+16)
        m.data(op_addr, 1, 5)
        # Two distinct translation units define local functions named ops().
        require(op_addr in {a for a, _ in m.symbols.get(anon+ops+'(int, ...)', [])}
                and op_addr in m.labels and (op_addr == m.ptr(m.address('gN150BootTrace', 32)+16)
                if name=='gN150BootSubmission' else op_addr not in ops_targets), 'module lifecycle callback ' + name)
        ops_targets.add(op_addr)
        for j, callback in enumerate(callbacks):
            fn = anon + callback
            dest = m.ptr(addr+24+8*j)
            require(dest == m.address(fn) and m.labels.get(dest) == fn, 'callback ' + fn)
            m.data(dest, 1, 5)
            frame(fn)
            print(f'CALLBACK={callback} slot={j} target={dest:#x}')
        print(f'MODULE_SLOT={i} name={suffix} bytes={size} flags={flags} ops={op_addr:#x}')

    # TL06 adds detach. Truncated TL05 tables, zero-filled fields and
    # swapped callbacks must fail even when all labels are still present.
    grant = m.address(anon+'kWindows', 48)
    providers = ('offerWindows', 'mapWindow', 'claimWindow', 'holdsWindow', 'detachWindow', 'neighbours')
    for i, leaf in enumerate(providers):
        fn = m.function(anon+leaf)
        dest = m.address(fn)
        require(m.ptr(grant+8*i) == dest, 'wrong grant slot ' + str(i))
        frame(fn)
        print(f'GGTT_PROVIDER_SLOT={i} name={leaf} target={dest:#x}')

    for method in ('CandidateEngineOwner', 'start', 'prepare', 'submit', 'poll', 'close'):
        m.edge(anon+'launch', 'CandidateEngineOwner::'+method)
    inspect = m.function(anon+'inspectQualified')
    m.address_edge(anon+'qualified', inspect)
    m.address_edge(anon+'qualified', m.function(anon+'dropFirmware'))
    m.address_edge(anon+'qualified', anon+'sWindows')
    for target in (anon+'sWindows', anon+'kWindows', inspect):
        m.address_edge('::windowProvider', target)
    for caller, target in (
            ('CandidateEngineOwner::CandidateEngineOwner', '::windowProvider'),
            ('CandidateEngineOwner::prepare', 'NativeCopySession::prepare'),
            ('NativeCopySession::prepare', 'CopyJob::prepare'),
            ('CopyJob::prepare', 'CopyJob::prepareInternal'),
            ('NativeCopyController::inspect', 'NativeGpuMmio::chooseWindow'),
            ('NativeGpuMmio::chooseWindow', 'NativeGpuMmio::discover'),
            ('NativeCopyController::stage', 'NativeGpuMmio::originals'),
            ('NativeGpuMmio::reserve', 'NativeGpuMmio::originals')):
        m.edge(caller, target)
    for stem in ('NativeGpuMmio::chooseWindow', 'NativeGpuMmio::discover', 'NativeGpuMmio::originals',
                 'NativeTranslatedDma::seal', 'NativeCopyController::inspect', 'CopyJob::prepareInternal'):
        frame(m.function(stem))
    imports = sp.check_output(['nm', '-u', path], text=True)
    require('__atomic_' not in imports and '__cxa_guard_' not in imports, 'unexpected C++ runtime')
    print('BCS0_MODULE_LINKAGE=PASS STATIC_ONLY local_PLT_GOT_resolved external_and_indirect_costs_excluded')


if __name__ == '__main__':
    verify_zip(verify, sys.argv[1])
