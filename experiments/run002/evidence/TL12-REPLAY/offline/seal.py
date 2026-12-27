#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reachable call sites, decoded x86-64 control flow only. No execution."""
from pathlib import Path
import hashlib, re, subprocess, sys
import run002_native_stack as s


def need(ok, what):
    if not ok:
        raise ValueError(what)


def read(path):
    raw = path.read_bytes()
    print(path.name, hashlib.sha256(raw).hexdigest())
    text = subprocess.check_output(
        ['objdump', '-dzwC', '-M', 'intel', '--no-show-raw-insn', path], text=True)
    labels, groups, slots = s.parse(text)
    reloc, words = s.read_image(path)
    graph, code = {}, {}
    for entry, rows in groups.items():
        name = labels[entry]
        info = s.analyse(entry, rows, labels, slots, reloc, words)
        graph[name] = info
        code[name] = {pc: rows[pc] for pc in sorted(info['depths'])}
    return raw, graph, code


def calls(graph, name, target):
    dest = s.symbol(graph, 'n150_copy::' + target)
    hits = [pc for pc, to, *_ in graph[name]['calls'] if to == dest]
    need(hits, name + ' -> ' + dest)
    print(name.split('(')[0], target, *(hex(x) for x in hits))
    return hits


def check(rows, held, restore):
    pcs = list(rows)
    nxt = dict(zip(pcs, pcs[1:]))
    links = {}
    for pc, (op, args, _) in rows.items():
        to = set()
        if op.startswith('j'):
            first = args.split()[0]
            need(re.fullmatch('[a-f0-9]+', first), 'indirect jump in restoreMapping')
            dst = int(first, 16)
            if dst in rows:
                to.add(dst)
        if op not in ('jmp', 'ret', 'retq', 'ud2', 'hlt', 'int3') and pc in nxt:
            to.add(nxt[pc])
        links[pc] = to

    def reaches(src, dst, omit=()):
        work, seen = [src], set(omit)
        while work:
            pc = work.pop()
            if pc in seen:
                continue
            if pc == dst:
                return True
            seen.add(pc)
            work.extend(links[pc])
        return False

    candidates = []
    for pc, (op, args, _) in rows.items():
        if op != 'call' or not args.endswith('+0x60]'):
            continue
        i = pcs.index(pc)
        before = []
        for p in reversed(pcs[max(0, i - 12):i]):
            op1, arg1, _ = rows[p]
            if op1.startswith('j') or op1 in ('ret', 'call'):
                break
            before.append((p, op1, arg1))
        purpose = [p for p, op1, arg1 in before if op1 == 'mov' and arg1 == 'edx,0x4']
        if not purpose:
            continue
        need(any((q, a) in (('xor', 'ecx,ecx'), ('mov', 'ecx,0x0'))
                 for _, q, a in before), 'missing null retired token')
        candidates.append((pc, purpose[0]))
    need(len(candidates) == 1, 'unique SealReturn call via handoff.park')
    seal, purpose = candidates[0]
    pre = [p for p in held if reaches(p, seal)]
    post = [p for p in held if reaches(seal, p)]
    need(len(pre) == len(post) == 1 and pre != post, 'missing returnHeld bracket')
    sequence = [pre[0], seal, post[0], restore]
    guards = []
    for a, b in zip(sequence, sequence[1:]):
        need(reaches(a, b), 'broken seal route ' + hex(a))
        j = nxt[a]
        while rows[j][0] not in ('je', 'jne'):
            op = rows[j][0]
            need(op in ('mov', 'movzx', 'test', 'cmp', 'nop')
                 and pcs.index(j) - pcs.index(a) < 9,
                 'unreviewed bool guard at ' + hex(j))
            j = nxt[j]
        prev = rows[pcs[pcs.index(j) - 1]]
        need(prev[0] in ('test', 'cmp'), 'missing status test')
        taken = int(rows[j][1].split()[0], 16)
        good, bad = (taken, nxt[j]) if rows[j][0] == 'jne' else (nxt[j], taken)
        need(reaches(good, b) and not reaches(bad, b) and not reaches(bad, restore),
             'failure reaches protected step ' + hex(j))
        need(not reaches(a, b, [j]), 'bypassed result branch')
        guards.append(j)
    for pin in (purpose, seal, post[0]):
        need(not reaches(pre[0], restore, [pin]), 'unsealed restore route')
    return sequence, guards, purpose


def main(folder):
    a, g, c = read(folder / s.NAMES[0])
    b, p, _ = read(folder / s.NAMES[3])
    s.private_versions(a, b)
    for method, pc in s.preimage_edges(p):
        print('park ->', method, hex(pc))
    s.return_entries(g, p)
    dma = 'NativeTranslatedDma::'
    name = s.symbol(g, 'n150_copy::' + dma + 'restoreMapping')
    held = calls(g, name, dma + 'returnHeld')
    restore, = calls(g, name, 'VtdRegisterLease::restore')
    for src, dst in (('NativeGpuMmio::confirmPark', 'NativeGpuMmio::returnStopped'),
                     ('NativeGpuMmio::restore', 'GgttReservation::restore'),
                     (dma + 'beginReturn', dma + 'verify'),
                     (dma + 'returnHeld', dma + 'verify')):
        calls(g, s.symbol(g, 'n150_copy::' + src), dst)
    rows = c[name]
    try:
        seq, guards, purpose = check(rows, held, restore)
    except Exception:
        for pc, (op, args, _) in rows.items():
            print('RESTORE', hex(pc), op, args)
        raise
    print('HELD SEAL HELD RESTORE', *(hex(x) for x in seq))
    for pos in [purpose, seq[1], *guards]:
        other = rows.copy()
        op, args, rip = rows[pos]
        other[pos] = (({'je': 'jne', 'jne': 'je'}[op], args, rip)
                      if pos in guards else ('nop', '', None))
        try:
            check(other, held, restore)
        except ValueError:
            print('REJECT decoded mutation', hex(pos))
        else:
            raise ValueError('mutation accepted ' + hex(pos))
    print('TL12_SEAL_STATIC=PASS mutations=5 indirect target identity and hardware excluded')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
