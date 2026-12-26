#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL08. Verify the x86-64 Haiku C++ ABI and local call edges in a diagnostics ZIP.
Place next to linkage.py and run002_native_stack.py. Never executes target code.
This does not certify register arguments, inlined code, a boot or a GPU result.
"""
import argparse
import hashlib
from pathlib import Path
import runpy
import subprocess as sp
import tempfile
import zipfile

MODULE = 'n150_offscreen_review'
FILES = (MODULE, 'n150_run002', 'n150_display_owner', 'n150_platform_46d4_contract',
         'intel_extreme_n150_candidate', 'intel_extreme.accelerant',
         'intel_extreme_n150.accelerant', 'n150-candidate-report', 'n150-report')
CLASSES = ('CandidateEngineOwner', 'NativeCopySession', 'CopyJob')
NS = 'n150_copy::'
SUBMIT = [NS+c+'::submit(unsigned long, unsigned long, unsigned long)' for c in CLASSES[:2]]
# CopyJob::submit itself kept its JobObserver, not an extra timestamp parameter.
SUBMIT.append(NS+'CopyJob::submit(unsigned long, unsigned long, n150_copy::JobObserver const&)')
POLL = [NS+c+'::poll(n150_copy::Check&, unsigned long const*)' for c in CLASSES]
OLD = [NS+c+'::submit(unsigned long, unsigned long)' for c in CLASSES[:2]]
OLD += [NS+c+'::poll(n150_copy::Check&)' for c in CLASSES]
OLD += [NS+c+'::traceBoot()' for c in CLASSES[:2]]
OLD += [NS+'NativeGpuMmio::limitWrites(unsigned long)']


def require(ok, message):
    if not ok:
        raise ValueError(message)


def validate_module(link, path):
    m = link['Module'](path)  # objdump, PT_LOAD ranges, local PLT/GOT and CFG
    launch = '(anonymous namespace)::launch()'
    table = m.address('modules', 40)
    exercise = m.address('gN150BootExercise', 40)
    require(m.ptr(table) == exercise and m.ptr(exercise+24) == m.address(launch),
            'launch is not the exercise callback')
    m.data(m.address(launch), 1, 5)
    dyn = sp.check_output(['nm', '-D', '-C', '--defined-only', path], text=True).splitlines()
    dyn = [row.split(maxsplit=2) for row in dyn]
    reloc = sp.check_output(['readelf', '-WrC', path], text=True).splitlines()

    def hits(source, target):
        return [(pc, kind, tail) for pc, name, _, tail, kind in m.funcs[source]['calls']
                if name == target]

    def edge(source, target):
        calls = hits(source, target)
        require(calls, 'missing reachable call or tail jump '+source+' -> '+target)
        for pc, kind, tail in calls:
            m.data(pc, 1, 5)
            if kind in ('plt', 'got'):
                # The CFG resolves this exact site by slot address. Also check
                # that the relocation names this method, not just an alias.
                rows = [r.split(maxsplit=4) for r in reloc if r.endswith(' '+target+' + 0')]
                require(any(len(r) == 5 and r[2] in ('R_X86_64_JUMP_SLOT', 'R_X86_64_GLOB_DAT')
                            and int(r[3], 16) == m.address(target) and r[4] == target+' + 0'
                            for r in rows), 'missing local relocation '+target)
            print(f'TL08_EDGE pc={pc:#x} kind={kind} tail={int(tail)} {source} -> {target}')

    for name in SUBMIT + POLL:
        addr = m.address(name)
        require(name in m.funcs and m.labels.get(addr) == name, 'method is not code '+name)
        m.data(addr, 1, 5)
        require([r for r in dyn if len(r) == 3 and r[2] == name] == [[f'{addr:016x}', 'T', name]],
                'missing or ambiguous dynamic definition '+name)
        print(f'TL08_METHOD address={addr:#x} {name}')

    edge(launch, NS+'confirmBootGrant(n150_copy::PrepareDiagnostic const&)')
    for owner, session, job in (SUBMIT, POLL):
        if hits(launch, owner):
            edge(launch, owner)
        else:
            wrappers = [f for f in m.funcs if '::verifyPair<' in f
                        and hits(launch, f) and hits(f, owner)]
            require(len(wrappers) == 1, 'cannot establish launch path to '+owner)
            edge(launch, wrappers[0])
            edge(wrappers[0], owner)
        edge(owner, session)
        edge(session, job)

    optional = [NS+'NativeGpuMmio::limitWrites(unsigned long, unsigned long)']
    optional += [NS+c+'::traceBoot(unsigned long)' for c in CLASSES[:2]]
    optional += [NS+c+'::proofClock() const' for c in CLASSES]
    for name in optional:
        print('TL08_INLINE', 'symbol' if name in m.funcs else 'not separately observable', name)


def verify(archive, replay):
    link = runpy.run_path(str(replay/'linkage.py'))
    with tempfile.TemporaryDirectory() as work, zipfile.ZipFile(archive) as z:
        stale = set()
        for leaf in FILES:
            key = 'native/'+leaf
            require(z.namelist().count(key) == 1, 'absent or duplicate '+key)
            path = Path(work)/leaf
            data = z.read(key)
            require(data[:7] == b'\x7fELF\x02\x01\x01', 'bad ELF '+leaf)
            path.write_bytes(data)
            for flags in (['-C'], ['-D', '-C']):
                output = sp.check_output(['nm', *flags, path], text=True, stderr=sp.PIPE)
                for name in OLD:
                    if name in output:
                        stale.add((leaf, name))
                for line in output.splitlines():
                    if any(name in line for name in SUBMIT + POLL):
                        require(leaf == MODULE and not line.lstrip().startswith(('U ','w ','v ')),
                                'foreign or unresolved method '+leaf+' '+line)
        for leaf, name in sorted(stale):
            print('TL08_STALE', leaf, name)
        require(not stale, 'old TL06 methods remain')
        path = Path(work)/MODULE
        print('TL08_ELF_SHA256='+hashlib.sha256(path.read_bytes()).hexdigest())
        validate_module(link, path)
        print('TL08_CPP_ABI=PASS files=9 changed=5 unchanged_submit=1 static_only=1')


if __name__ == '__main__':
    here = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--replay-dir', type=Path,
                        default=here if (here/'linkage.py').exists() else here.parent/'out/replay')
    args = parser.parse_args()
    try:
        verify(args.archive, args.replay_dir.resolve())
    except (ValueError, KeyError, OSError, sp.CalledProcessError, zipfile.BadZipFile) as exc:
        parser.exit(1, 'TL08_CPP_ABI=FAIL '+str(exc)+'\n')
