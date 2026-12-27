#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL08. Verify the reachable RIP references to full loaded C strings."""
from pathlib import Path
import runpy
import sys

shared = runpy.run_path(str(Path(__file__).resolve().with_name('linkage.py')))
require = shared['require']
anon = shared['anon']

# Match the entire compiler string at the address passed by LEA, including
# the leading %s for the SID and either the suffix argument or literal end.
# An interior substring, a detached string or a stale TL05 format must fail.
formats = {
    'final': ('%sn150_final outcome=%u startup=%d teardown=%d elapsed_us=%llu submitted=%u '
              'verified=%u copy=%u/%u fill=%u/%u%s\n'),
    'prepare': ('%sn150_prepare reason=%s preflight=%s ggtt=%s checked=%u zero=%u occupied=%u '
                'unstable=%u unavailable=%u longest=%u metadata=%u%s\n'),
    'timing': ('%sn150_timing start_us=%llu prepare_us=%llu submit_us=%llu poll_us=%llu '
               'return_us=%llu budget_us=90000%s\n'),
    'proof': '%sn150_proof load=%u restored=%u index=%u limit=%u proved_us=%llu end\n',
    'submission': ('%sn150_submission mode=%s init_stop=%u stage=%s reason=%s words=%u '
                   'attempt=%u posted=%u retired=%u sampled=%u stop=%u idle=%u pte=%u/%u '
                   'cancel=%u sq_restored=%u ring=%u binding=%u%s%s end\n'),
    'capture': '%sn150_capture read=%d put=%d failed_puts=%02x%s\n',
    'windows': '%sn150_windows allowed=%u tried=%u first=%s selected=%s skip=%s reserve=%s%s\n',
    'scan4': '%sn150_scan4 z=%u np=%u p=%u guard=%u deny=%u same=%u run=%u free=%u span=%u saved=%u change=%u miss=%u last=%u tail=%u end\n',
    'grant': '%sn150_grant source=%s allocation=%s inventory=%u eligible=%u pages=%u ranges=%u%s end\n',
    'range': ('%sn150_range ordinal=%u index=%u ggtt=%s checked=%u zero=%u occupied=%u '
              'unstable=%u unavailable=%u longest=%u metadata=%u end\n'),
}
phases = {
    'pte_original': ('originals',),
    'pte_bind': ('bcsWrite', 'bindEngine'),
    'pte_owner': ('broker', 'ioWrite', 'ioRead', 'ioInvalidate', 'reserve'),
    'pte_descriptor': ('reg','checkSubmission'),
    'pte_load': ('reg','checkSubmission'),
    'pte_postload': ('broker',),
    'pte_retirement': ('markRetired',),
    'pte_restore': ('restore', 'ioWrite', 'ioRead', 'ioInvalidate'),
    'search_deadline': ('chooseWindow',),
}


def references(m, label, value):
    needle = value.encode('ascii') + b'\0'
    locations = []
    for va, off, size, flags in m.loads:
        if not flags & 4:
            continue
        pos = off
        while (at := m.raw.find(needle, pos, off + size)) >= 0:
            addr = va + at - off
            require(m.data(addr, len(needle)) == needle, 'bad loaded literal ' + label)
            locations.append(addr)
            pos = at + 1
    require(locations and len(set(locations)) == len(locations), 'missing or ambiguous loaded literal ' + label)
    hits = []
    for fn, body in m.code.items():
        for pc, (op, _, addr) in body.items():
            if op == 'lea' and addr in locations:
                m.data(pc, 1, 5)
                hits.append((pc, addr, fn))
                print(f'LITERAL={label} pc={pc:#x} -> {addr:#x} {fn}')
    require(hits, 'no reachable RIP reference for ' + label)
    return hits


def boot_item(m, value, callers):
    hits = references(m, value, value)
    # The getter may be inlined in a provider or shared by multiple
    # providers. Follow only the resolved in-module call graph.
    readers = {fn for _, _, fn in hits if 'get_boot_item@KERNEL_BASE' in m.funcs[fn]['external']}
    require(readers, 'missing boot item import in literal consumer ' + value)
    for stem in callers:
        pending, seen = [m.function(anon+stem)], set()
        while pending:
            fn = pending.pop()
            if fn in seen:
                continue
            seen.add(fn)
            if fn in readers:
                print(f'BOOT_ITEM={value} caller={stem} reader={fn}')
                break
            pending.extend(target for _, target, _, _, _ in m.funcs[fn]['calls'])
        else:
            raise ValueError(f'no resolved path from {stem} to {value}')


def verify(path):
    m = shared['Module'](path)
    require(not any(f'renku/n150/ggtt-gate/v{v}\0'.encode() in m.raw for v in (1, 2, 3)),
            'legacy GGTT boot item in offscreen ELF')
    m.edge(anon+'launch','n150_copy::confirmBootGrant')
    m.edge('n150_copy::confirmBootGrant','n150_copy::PrepareDiagnostic::matchesGrant')
    m.edge('n150_copy::confirmBootGrant',anon+'ticketControl')
    selected = {}
    for label, methods in phases.items():
        sites = references(m, label, label)
        selected[label] = {fn for _, _, fn in sites if any(
            'NativeGpuMmio::' + method + '(' in fn for method in methods)}
        require(selected[label], 'literal outside required GGTT method ' + label)
    require(any('::checkSubmission(' in f for f in selected['pte_descriptor'] & selected['pte_load']),
            'descriptor and LOAD checks missing from the same managed guard')
    m.edge('NativeGpuMmio::reg','NativeGpuMmio::checkSubmission')
    emitter = m.function(anon+'emitFinal')
    require('dprintf@KERNEL_BASE' in m.funcs[emitter]['external'], 'missing kernel logger in emitter')
    for label, fmt in formats.items():
        require(any(fn == emitter for _, _, fn in references(m, label, fmt)),
                'wrong log format owner ' + label)
    boot_item(m, 'renku/n150/session/v1', ['exerciseOps','launch','report'])
    boot_item(m, 'renku/n150/ggtt-gate/v4', [
        'offerWindows', 'mapWindow', 'claimWindow', 'holdsWindow', 'detachWindow', 'dropFirmware'])

    # Preserve the reachable instruction sequence for manual ordering review.
    seen = set()
    for label in ('pte_descriptor', 'pte_load', 'pte_retirement', 'pte_bind', 'pte_postload'):
        for fn in sorted(selected[label]):
            if fn in seen:
                continue
            seen.add(fn)
            print('DISASSEMBLY', fn)
            for pc, (op, args, rip) in m.code[fn].items():
                ref = '' if rip is None else f' # {rip:#x}'
                print(f'{pc:x}: {op} {args}{ref}'.rstrip())
    print('COMPILED_GGTT_PHASE_REFERENCES=9/9 SUBMISSION_V1=1/1 TIMING_CAPTURE_PREPARE_WINDOWS_PROOF=5/5 '
          'FINAL_GRANT_RANGE_SCAN=4/4 GGTT_V4_SESSION_V1=2/2 STATIC_ONLY')


if __name__ == '__main__':
    shared['verify_zip'](verify, sys.argv[1])
