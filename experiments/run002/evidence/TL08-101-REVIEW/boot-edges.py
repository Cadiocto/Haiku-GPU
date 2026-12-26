#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL08 compiler-specific static checks on unpacked x86-64 Live artifacts.
No target ELF is loaded or executed. This checks selected ABI edges and
instruction patterns, not runtime control flow or successful publication.
"""
from pathlib import Path
import hashlib
import re
import struct
import subprocess as sp
import sys

GATE = b'renku/n150/ggtt-gate/v3\0'
LEGACY = (b'renku/n150/ggtt-gate/v1\0', b'renku/n150/ggtt-gate/v2\0')
SID = b'renku/n150/session/v1\0'
GOP = b'_boot_efi n150_gop_exit_v1\0'
EXERCISE = b'generic/n150_offscreen_review/candidate_boot_exercise/v1\0'
ANON = '(anonymous namespace)::'
NS = 'n150_gate::'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def cmd(*args):
    return sp.check_output(args, text=True)


class Elf:
    def __init__(self, path):
        self.path = path
        require(not path.is_symlink() and path.is_file(), f'not a file: {path}')
        self.raw = path.read_bytes()
        header = struct.unpack_from('<16sHHIQQQIHHHHHH', self.raw)
        require(header[0][:7] == b'\x7fELF\x02\x01\x01'
                and header[1] in (2, 3) and header[2:4] == (62, 1)
                and header[8:10] == (64, 56), f'not x86-64: {path}')
        self.loads = []
        for i in range(header[10]):
            kind, flags, off, va, _, n, size, _ = struct.unpack_from(
                '<IIQQQQQQ', self.raw, header[5] + i*header[9])
            if kind == 1:
                require(off+n <= len(self.raw) and size >= n, 'invalid segment')
                self.loads.append((va, off, n, size, flags))
        self.sym = {}
        for line in cmd('nm', '-SC', '--defined-only', path).splitlines():
            p = line.split(maxsplit=3)
            if len(p) == 4:
                self.sym.setdefault(p[-1], []).append((int(p[0], 16), int(p[1], 16)))
        self.reloc = {}
        for line in cmd('readelf', '-Wr', path).splitlines():
            p = line.split()
            if len(p) >= 3 and p[2].startswith('R_X86_64_'):
                self.reloc.setdefault(int(p[0], 16), []).append(p[2:])
        self.cache = {}
        self.pcs = {}
        require(not any(old in self.raw for old in LEGACY), f'legacy boot item: {path.name}')
        print(path.name, hashlib.sha256(self.raw).hexdigest())

    def has(self, key):
        return any(f & 4 and key in self.raw[o:o+n] for _, o, n, _, f in self.loads)

    def ptr(self, va, size, flags=4):
        offsets = [o+va-b for b, o, n, _, f in self.loads
                   if b <= va and va+size <= b+n and f & flags == flags]
        require(len(offsets) == 1 and size > 0, f'{self.path.name}: nonunique PT_LOAD {va:x}')
        return self.raw[offsets[0]:offsets[0]+size]

    def match(self, name):
        return [v for k, vals in self.sym.items() for v in vals
                if k == name or (k.startswith(name+'(') and '[clone' not in k and '::{lambda' not in k)]

    def symbol(self, name):
        matches = self.match(name)
        require(len(matches) == 1, f'{self.path.name}: expected one {name}, got {len(matches)}')
        return matches[0]

    def function(self, name):
        va, size = self.symbol(name)
        self.ptr(va, size, 5)
        return va

    def relative(self, slot):
        raw = struct.unpack('<Q', self.ptr(slot, 8))[0]
        entries = self.reloc.get(slot, [])
        require(len(entries) == 1 and entries[0][0] == 'R_X86_64_RELATIVE'
                and int(entries[0][1], 16) == raw, f'unexpected relocation at {slot:x}')
        return raw

    def dis(self, name):
        if name not in self.cache:
            start = self.function(name)
            end = start + self.symbol(name)[1]
            text = cmd('objdump', '-dwC', '--no-show-raw-insn',
                       '--start-address='+hex(start), '--stop-address='+hex(end), self.path)
            ins = re.findall(r'^\s*([a-f0-9]+):\s+(.+)$', text, re.M)
            self.pcs[name] = [int(pc, 16) for pc, _ in ins]
            rows = [r for _, r in ins]
            self.cache[name] = [' '.join(row.split()) for row in rows]
            require(rows, 'empty disassembly: '+name)
        return self.cache[name]

    def refs(self, rows, key):
        for i, row in enumerate(rows):
            m = re.match(r'lea .*?\(%rip\),%(\w+) # ([0-9a-f]+)', row)
            if m:
                reg, va = m[1], int(m[2], 16)
            else:
                m = re.match(r'mov(?:abs)? \$0x([0-9a-f]+),%(\w+)$', row)
                if not m:
                    continue
                reg, va = m[2], int(m[1], 16)
            if any(b <= va and va+len(key) <= b+n for b, _, n, _, _ in self.loads):
                if self.ptr(va, len(key)) == key:
                    yield i, reg

    def lookups(self, rows, key, api='get_boot_item'):
        for i, reg in self.refs(rows, key):
            for j in range(i+1, min(i+10, len(rows))):
                if re.match(r'callq? ', rows[j]):
                    if ('<'+api+'@plt>' in rows[j] and
                            (reg == 'rdi' or 'mov %'+reg+',%rdi' in rows[i+1:j])):
                        yield j
                    break


def edge(rows, name):
    return any(re.match(r'(call|jmp)q? [0-9a-f]+ <'+re.escape(name)+r'(?:\(|>|@plt>)', row)
               for row in rows)


def unique(items, label):
    values = list(items)
    require(len(values) == 1, f'{label}: got {len(values)} sites')
    return values[0]


def branch(row, op, dest):
    return row.startswith(f'{op} {dest:x} <')


def published(k, name, key, location, length):
    rows = k.dis(name)
    for i, reg in k.refs(rows, key):
        if reg != 'rdi':
            continue
        for j in range(i+1, min(i+6, len(rows))):
            if '<add_boot_item>' in rows[j]:
                args = rows[j-3:j]
                if (i == j-1 and args[:2] == [f'mov ${length:#x},%edx', f'mov ${location:#x},%rsi']
                        and rows[j] == f'call {k.function("add_boot_item"):x} <add_boot_item>'):
                    return j
    raise ValueError(f'{name}: no exact add_boot_item of {key!r}')


def verify_kernel(k):
    table, size = k.symbol(NS+'sGgttService')
    names = ('mapGgtt', 'bindGgtt', 'allocateGgtt', 'controlGgtt', 'attachGgtt', 'detachGgtt')
    targets = [k.function(NS+n) for n in names]
    require(size == 64 and len(set(targets)) == 6, 'invalid v3 table')
    require(struct.unpack('<II7Q', k.ptr(table, size)) == (3, 64, 0, *targets),
            'v3 slot/target mismatch or non-null permit')
    require(not any('permitGgtt(' in name for name in k.sym), 'legacy permitGgtt present')
    require(not any(table <= offset < table+size for offset in k.reloc),
            'unexpected kernel service relocation')
    published(k, 'frame_buffer_console_init_post_vm', GATE, table, size)
    for name in ('mapGgtt', 'attachGgtt', 'allocateGgtt'):
        rows = k.dis(NS+name)
        require(edge(rows, NS+'mapGgttPage') or
                (edge(rows, NS+'mapTicket') and edge(k.dis(NS+'mapTicket'), NS+'mapGgttPage')),
                'missing VM map edge in '+name)
    for name in ('allocateGgtt', 'detachGgtt'):
        require(edge(k.dis(NS+name), 'delete_area'), 'missing VM release in '+name)
    platform = k.dis('arch_platform_init_post_vm')
    helper = unique((key for key in k.sym if key.startswith('bool n150_efi::importedGop<')),
                    'GOP import helper')
    imported = unique((i for i, row in enumerate(platform)
                       if row == f'call {k.function(helper):x} <{helper}>'), 'GOP import')
    require(k.has(GOP) and len(list(k.refs(k.dis(helper), GOP))) == 3,
            'missing GOP field checks inside import helper')
    inv, n = k.symbol('arch_platform_init_post_vm::sN150Inventory')
    require(n == 3088, 'inventory ABI')
    publication = published(k, 'arch_platform_init_post_vm', b'renku/n150/efi-reservations/v1\0', inv, n)
    guard = platform[publication+1:imported]
    require(guard[0] == 'test %eax,%eax' and guard[1].startswith('jne ')
            and edge(guard, 'get_boot_item') and f'cmp ${inv:#x},%rax' in guard
            and any(row.startswith('cmpq $0xc10,') for row in guard), 'EFI inventory readback')
    after = platform[imported+1:]
    require(after[0] == 'test %al,%al' and after[1].startswith('je ')
            and any('cmpq $0x8ca000,' in r and '<n150_gate::state+0x100>' in r for r in after)
            and any(r.startswith('mov %rax,') and '<n150_gate::state+0xa0>' in r for r in after)
            and any(r.startswith('movq $0xffffffffffffffff,') and '<n150_gate::state+0xa0>' in r
                    for r in after), 'GOP inheritance guards/stores')
    print('KERNEL_EFI_HANDOFF=inventory+readback importedGop v1 retained-length and poison stores')
    print('KERNEL_GGTT_PUBLICATION=post_vm v3 bytes=64 permit=NULL map bind allocate control attach detach')
    session, size = k.symbol('vfs_mount_boot_file_system::session')
    require(size == 16 and any(b <= session and session+size <= b+mem and f & 6 == 6
                              for b, _, _, mem, f in k.loads), 'invalid session backing')
    mounted = k.dis('vfs_mount_boot_file_system')
    pub = published(k, 'vfs_mount_boot_file_system', SID, session, 16)
    at = unique((i for i,r in enumerate(mounted) if r == 'rdrand %rax'), 'RDRAND site')
    require(mounted[at-7:at-4] == ['mov $0x1,%eax', 'cpuid', 'and $0x40000000,%ecx']
            and mounted[at-4].startswith('je ') and mounted[at-1] == 'mov $0xa,%ecx'
            and mounted[at+1] == 'setb %dil' and mounted[at+5] == 'test %dil,%dil'
            and mounted[at+9] == 'cmp %rax,%rsi', 'SID generation missing')
    for delta, idx in ((0, pub-7), (8, pub-5)):
        ref = f'# {session+delta:x} <vfs_mount_boot_file_system::session'
        require(ref in mounted[idx] and mounted[idx].startswith('cmpq $0x0,')
                and mounted[idx+1].startswith('je ')
                and any(row.startswith('mov %rax,') and ref in row for row in mounted),
                'missing nonzero check or session word store')
    print('KERNEL_SID_PUBLICATION=v1 bytes=16 CPUID RDRAND add_boot_item')


def gate_client(e, caller, offset):
    rows = e.dis(ANON+caller)
    site = unique(e.lookups(rows, GATE), caller+' gate lookup')
    seq = rows[site:site+26]
    require(seq[1] == 'test %rax,%rax' and re.fullmatch(r'cmpq \$0x40,-0x[0-9a-f]+\(%rbp\)', seq[3])
            and seq[5] == 'cmpl $0x3,(%rax)' and seq[7] == 'cmpl $0x40,0x4(%rax)'
            and seq[9] == 'cmpq $0x0,0x10(%rax)', caller+' ABI')
    fail = seq[2].split()[1]
    def guard(idx, op):
        require(seq[idx].startswith(f'{op} {fail} <'), f'{caller} guard {idx}')
    for idx, op in ((2, 'je'), (4, 'jne'), (6, 'jne'), (8, 'jne'), (10, 'je')):
        guard(idx, op)
    if caller != 'screenLocked':
        win, size = e.symbol(ANON+'sWindows')
        require(size == 248, 'sWindows ABI')
        issuer = f'# {win+0xa8:x} <{ANON}sWindows+0xa8>'
        ticket = f'# {win+0x78:x} <{ANON}sWindows+0x78>'
        arg = '%rdx' if caller == 'offerWindows' else '%rdi'
        require(any(r.startswith('lea ') and ','+arg+' '+ticket in r for r in seq),
                caller+' wrong ticket address')
        if caller == 'offerWindows':
            require(issuer in seq[20], 'allocation issuer')
        else:
            reg = {'ticketControl':'%r12', 'mapWindow':'%r14', 'detachWindow':'%rbx'}[caller]
            require(any(r.startswith('mov ') and ','+reg+' '+issuer in r for r in rows[:site])
                    and seq[11] == 'cmp %rax,'+reg, caller+' issuer comparison')
    if caller in ('screenLocked', 'offerWindows'):
        start = 14 if caller == 'screenLocked' else 11
        for i in range(4):
            j = start+2*i
            require(seq[j] == f'cmpq $0x0,{32+8*i:#x}(%rax)', caller+' missing slot guard')
            guard(j+1, 'je')
    if caller == 'screenLocked':
        require(seq[11:13] == ['mov 0x18(%rax),%rcx', 'test %rcx,%rcx']
                and seq[25] == 'call *%rcx', 'bind slot')
        guard(13, 'je')
    elif caller == 'offerWindows':
        require(seq[20].startswith('mov %rax,') and '::sWindows+' in seq[20]
                and seq[24].startswith('mov %rsi,') and seq[25] == 'call *0x20(%rax)', 'allocate slot')
    else:
        guard(12, 'jne')
        if caller == 'ticketControl':
            require(seq[11] == 'cmp %rax,%r12' and seq[13:15] ==
                    ['mov 0x28(%r12),%rax', 'test %rax,%rax'] and seq[22] == 'jmp *%rax',
                    'control tail transfer')
            guard(15, 'je')
        else:
            require(seq[11].startswith('cmp %rax,%') and issuer in seq[13]
                    and ',%rax #' in seq[13]
                    and seq[19 if caller == 'mapWindow' else 16] == f'call *{offset:#x}(%rax)',
                    caller+' wrong slot')
    print('KERNEL_GGTT_CLIENT', caller, 'slot_offset', offset, 'v3 bytes=64')


def cfg(rows, pcs):
    idx = {pc:i for i,pc in enumerate(pcs)}
    require(len(idx)==len(rows), 'duplicate PC')
    out = {}
    for i, row in enumerate(rows):
        op = row.split()[0]
        dest = set()
        if op.startswith('j'):
            m = re.match(r'^j\w+\s+([0-9a-f]+)(?:\s|$)',row)
            require(m and int(m[1],16) in idx, 'unresolved branch '+row)
            dest.add(idx[int(m[1],16)])
        if op not in ('jmp','jmpq','ret','retq','ud2','hlt') and i+1<len(rows):
            dest.add(i+1)
        out[i] = dest
    def reach(src,remove=()):
        work,seen = [src],set()
        while work:
            i=work.pop()
            if i in seen or i in remove:
                continue
            seen.add(i)
            work.extend(out[i])
        return seen
    return out,reach

# These checks are deliberately tied to the x86-64 kernel build. Keep the
# offsets in sync with ScanoutGate.h, GgttPlan.h and CandidateVendorProfile.
# Reject a changed compiler sequence until the new disassembly is reviewed.
ALLOC = NS+'allocateGgtt'
CONTROL = NS+'controlGgtt'
OFFER = ANON+'offerWindows'
MMIO = 'n150_copy::NativeGpuMmio::'
CHOOSE = MMIO+'chooseWindow'
SAMPLE = MMIO+'searchTime'
COPY = 'rep movsl %ds:(%rsi),%es:(%rdi)'


def site(rows, text):
    return unique((i for i, row in enumerate(rows) if row == text), text)


def evidence(elf, name, sites):
    rows = elf.dis(name)
    pcs = elf.pcs[name]
    _, reach = cfg(rows, pcs)
    require(set(sites.values()) <= reach(0), 'unreachable clock path in '+name)
    for reason, at in sites.items():
        print(f'GGTT_V3={reason} pc={pcs[at]:#x} {rows[at]}')
    return [(elf, name, at, reason) for reason, at in sites.items()]


def issued_clock(k):
    rows = k.dis(ALLOC)
    pcs = k.pcs[ALLOC]
    _, reach = cfg(rows, pcs)
    times = [i for i,r in enumerate(rows) if edge([r], 'system_time')]
    require(len(times) == 2, 'allocation clock count')
    a, b = times
    release = unique((i for i, r in enumerate(rows) if edge([r], 'delete_area')), 'inventory close')
    done = site(rows, 'cmpl $0x9,0x28(%rbx)')
    require('mov %rsi,%r12' in rows[:a] and 'mov %rdx,%rbx' in rows[:a]
            and rows[a+1:a+3] == ['mov %rax,-0x30(%rbp)', 'test %rax,%rax']
            and rows[a+4] == 'cmp %r12,%rax' and rows[a+6:a+9] ==
            ['mov %r12,%rdx', 'sub %rax,%rdx', 'cmp $0x61a80,%rdx']
            and rows[a+10] == 'test %r12,%r12', 'allocation arguments or initial time range')
    fail = rows[a+3].split()[1]
    require(all(rows[a+i].startswith(f'{op} {fail} <')
                for i, op in [(3,'je'), (5,'jae'), (9,'ja'), (11,'js')]), 'initial time refusal')
    require(a < release < b and rows[release+2] == 'test %eax,%eax'
            and rows[release+3].startswith('jne ') and rows[release+5] == 'test %eax,%eax'
            and rows[release+6] == rows[release+3] and b == release+7,
            'missing close and area check before final clock')
    require(rows[b+2] == 'mov %rax,%r13' and edge([rows[b+3]], NS+'GgttLock::working')
            and rows[b+4] == 'test %al,%al' and rows[b+5].startswith('je ')
            and rows[b+6] == 'cmp -0x30(%rbp),%r13' and branch(rows[b+7],'jb',pcs[b+10])
            and rows[b+8] == 'cmp %r12,%r13' and branch(rows[b+9],'jb',pcs[done])
            and rows[b+10] == 'movl $0x7,0x28(%rbx)' and rows[done+1].startswith('jne '),
            'last <= now < until or issued status')
    residue = site(rows, 'mov %esi,0x2c(%rbx)')
    copy = site(rows, COPY)
    state, _ = k.symbol(NS+'state')
    require(done < residue < copy and rows[residue-1] == 'sub %r13d,%esi'
            and 'mov %r12d,%esi' in rows[done+2:residue-1]
            and 'mov $0xc,%ecx' in rows[done:copy] and 'mov %rbx,%rsi' in rows[residue:copy]
            and 'mov %rdx,0x8(%rbx)' in rows[residue:copy]
            and rows[copy-2:copy] == [f'mov ${state+0xc0:#x},%rdx', 'mov %rdx,%rdi'],
            'ticket +44 residue or 48-byte kernel ticket copy')
    for guard in (a, release, b, b+7, b+9, done+1, residue-1, residue):
        require(copy not in reach(0, {guard}), 'ticket copy bypasses clock guard')
    rows = k.dis(CONTROL)
    check = unique((i for i, row in enumerate(rows) if f'# {state+0xec:x} <{NS}state+0xec>' in row),
                   'issued.remainingUs comparison')
    require(rows[check-3:check-1] == ['mov 0x2c(%rdx),%ecx', 'test %ecx,%ecx']
            and rows[check-1].startswith('je ') and rows[check].startswith('cmp ')
            and '(%rip),%ecx #' in rows[check] and rows[check+1].startswith('jne ')
            and rows[check-1].split()[1] == rows[check+1].split()[1],
            'missing nonzero residue or exact ticket comparison')
    return (evidence(k, ALLOC, dict(initial=a, close=release, final=b, monotonic=b+7,
                        limit=b+9, status=done, subtract=residue-1, ticket=residue, retain=copy))
            + evidence(k, CONTROL, dict(nonzero=check-2, exact=check)))


def vendor_clock(m):
    rows = m.dis(OFFER)
    _, reach = cfg(rows,m.pcs[OFFER])
    call = site(rows,'call *0x20(%rax)')
    win, size = m.symbol(ANON+'sWindows')
    require(size == 248 and 'mov %r9,-0x50(%rbp)' in rows[:call]
            and rows[call-6] == 'mov -0x50(%rbp),%rcx'
            and rows[call-2] == 'mov 0x20(%rcx),%rsi' and rows[call-1].startswith('mov %rsi,')
            and f'(%rip) # {win+0x48:x} ' in rows[call-1]
            and ',%rdx #' in rows[call-4] and f'# {win+0x78:x} ' in rows[call-4],
            'window offer +32 deadline or ticket argument')
    get = unique((i for i,r in enumerate(rows) if f'# {win+0xa4:x} ' in r), 'ticket +44')
    put = unique((i for i,r in enumerate(rows) if f'# {win+0x44:x} ' in r), 'offer +28')
    require(call < get and put == get+1 and rows[get].startswith('mov ')
            and '(%rip),%eax #' in rows[get] and rows[put].startswith('mov %eax,')
            and '(%rip) #' in rows[put], 'provider did not forward remainingUs')
    copies = [i for i,r in enumerate(rows) if r == COPY]
    require(len(copies) == 2 and put < copies[0] and rows[copies[0]-2].startswith('lea ')
            and f',%rax # {win+0x28:x} ' in rows[copies[0]-2], 'provider offer source')
    for c in copies:
        require(all(r in rows[c-14:c] for r in (
               'mov -0x50(%rbp),%rdi','mov %rax,%rsi','mov $0x14,%ecx'))
               and all(c not in reach(0,{guard}) for guard in (call,get,put)),
               'incomplete 80-byte offer copy')
    # GCC x86_64 retains &sWindows.grant in rax through the issued-ticket
    # branch. Load all seven uint16 slots before copying the successful grant.
    first, success = copies
    slots = site(rows, 'movzwl 0x92(%rdx),%esi')
    fail = rows[first+2].split()[1]
    require(rows[call+2] == 'mov %eax,%edx' and rows[first+1] == 'test %dl,%dl'
            and all(rows[first+i].startswith(op+' '+fail+' <')
                    for i,op in [(2,'je'),(4,'jne'),(6,'je'),(8,'jne')])
            and rows[first+3].startswith('cmpl $0x9,') and f'# {win+0xa0:x} ' in rows[first+3]
            and rows[first+5].startswith('cmpq $0x0,') and f'# {win+0x80:x} ' in rows[first+5]
            and f'(%rip),%rbx # {win+0x78:x} ' in rows[first+7]
            and rows[first+7].startswith('cmp ') and slots == first+14 and success == slots+9,
            'provider success without issued ticket, generation or owner')
    require(rows[slots-4] == 'lea -0x1a(%rax),%rcx'
            and rows[slots-1] == 'lea -0x28(%rax),%rdx'
            and rows[slots+1:slots+4] == ['add $0x2,%rdx', 'mov %si,0x56(%rdx)', 'cmp %rcx,%rdx']
            and branch(rows[slots+4], 'jne', m.pcs[OFFER][slots])
            and all(success not in reach(0,{i}) for i in (slots,slots+2,slots+4)),
            'ticket to offer seven-slot loop')
    return evidence(m,OFFER,dict(until=call-2, saveUntil=call-1, allocate=call, read=get, forward=put,
            first=first, issued=first+3, generation=first+5, owner=first+7, slotStart=slots-1,
            slotRead=slots, slotWrite=slots+2, slotLoop=slots+4, success=success))


def mmio_clock(m):
    rows = m.dis(CHOOSE)
    pcs = m.pcs[CHOOSE]
    out, reach = cfg(rows,pcs)
    start = unique((i for i,r in enumerate(rows) if edge([r],'system_time')), 'search start')
    offer = site(rows, 'call *%rax')
    timeline = site(rows, 'mov 0x380(%rbx),%rax')
    budget = timeline+7
    require(rows[start-6] == 'mov 0x338(%rbx),%rsi' and rows[start-1] == 'mov %rsi,-0xa0(%rbp)'
            and rows[start+3] == 'mov -0xa0(%rbp),%rsi' and rows[start+4] == 'mov %rax,%rdx'
            and rows[start+12:start+19] == ['lea -0x1(%rdx),%rax','movabs $0x7ffffffffff9e57e,%rcx',
                'cmp %rax,%rcx','setb %cl','cmp %rsi,%rdx','setb %al','or %al,%cl']
            and branch(rows[start+19],'je',pcs[timeline])
            and branch(rows[timeline+4],'jb',pcs[start+20]), 'zero, overflow or elapsed clock regression')
    require(rows[start+1:start+3] == ['lea -0x80(%rbp),%rdi','mov $0x14,%ecx']
            and all(r in rows[start:timeline] for r in ('mov %rax,%rdx', 'mov %rax,0x330(%rbx)',
                'mov %rax,0x338(%rbx)', 'mov %rdi,-0x90(%rbp)', 'movabs $0x7ffffffffff9e57e,%rcx'))
            and rows[timeline+1] == 'test %rax,%rax' and branch(rows[timeline+2], 'je', pcs[timeline+6])
            and rows[timeline+3] == 'cmp (%rax),%rdx' and rows[timeline+4].startswith('jb ')
            and rows[timeline+5:budget+1] == ['mov %rdx,(%rax)', 'mov 0x330(%rbx),%rax','add $0x61a80,%rax']
            and 'mov %rax,-0x60(%rbp)' in rows[budget:offer]
            and rows[offer-4] == 'mov -0x90(%rbp),%r9'
            and 'mov (%rax),%rax' in rows[budget:offer], 'search start, timeline or offer +32 deadline')
    get = site(rows, 'mov -0x64(%rbp),%edx')
    last = unique((i for i in range(get+1,len(rows)) if rows[i] == 'mov %rax,0x338(%rbx)'), 'stamp install')
    require(offer < get and rows[get-4:get-1] == ['mov 0x330(%rbx),%rax',
            'lea 0x61a80(%rax),%rdx','cmp %rdx,-0x60(%rbp)'] and rows[get-1].startswith('jne ')
            and rows[get+1:get+3] == ['lea -0x1(%rdx),%ecx','cmp $0x61a7f,%ecx']
            and rows[get+3].startswith('ja ') and rows[get+4:last+1] == [
            'sub %rdx,%rax','add $0x61a80,%rax','mov %rax,0x338(%rbx)'],
            'deadline equality, remainingUs bounds or fLast derivation')
    first = min((i for i,r in enumerate(rows) if edge([r],SAMPLE)), default=-1)
    mapping = site(rows,'call *0x8(%rax)')
    require(get in reach(offer) and first in reach(last) and mapping in reach(first)
            and all(first not in reach(get-4,{i}) for i in range(get-3,last+1))
            and mapping not in reach(0,{first}) and rows[first-1] == 'mov %rbx,%rdi'
            and rows[first+1] == 'test %al,%al' and rows[first+2].startswith('je ')
            and all(rows[at].split()[1] == rows[first+2].split()[1]
                    for at in (timeline+4,get-1,get+3)), 'clock proof before writable map')
    fail = unique(out[first+2] - {first+3},'search time refusal')
    require(mapping not in reach(fail), 'clock rejection reaches writable mapping')
    rows = m.dis(SAMPLE)
    now = unique((i for i,r in enumerate(rows) if edge([r],'system_time')), 'consumer clock')
    require(rows[now+1] == 'test %rax,%rax' and rows[now+2].startswith('jle ')
            and rows[now+3] == 'cmp 0x338(%rbx),%rax' and rows[now+4].startswith('jb ')
            and rows[now+5:now+8] == ['mov %rax,%rdx','sub 0x330(%rbx),%rdx','cmp $0x61a7f,%rdx']
            and rows[now+8].startswith('ja ')
            and rows[now+9:now+11] == ['mov 0x380(%rbx),%rdx','test %rdx,%rdx']
            and branch(rows[now+11], 'je', m.pcs[SAMPLE][now+15])
            and rows[now+12]=='cmp (%rdx),%rax' and rows[now+13].startswith('jb ')
            and rows[now+14:now+17] == ['mov %rax,(%rdx)','mov $0x1,%edx','mov %rax,0x338(%rbx)']
            and all(rows[now+2].split()[1] == rows[now+i].split()[1] for i in (4,8,13)),
            'search clock regression, expiration or shared timeline guard')
    return (evidence(m,CHOOSE,dict(previous=start-6, begin=start, savedOffer=start+10,
                       overflow=start+14, regression=start+16, gate=start+19, offerPtr=offer-4,
                       floorCheck=timeline+3, floorSet=timeline+5,
                       budget=budget, offer=offer, echo=get-2, remaining=get,
                       bound=get+2, newFloor=last, resample=first, writable=mapping))
            + evidence(m,SAMPLE,dict(now=now, compare=now+3, reject=now+4,
                      cutoff=now+7, resumed=now+12, carried=now+14, fresh=now+16)))


def confirm_clock(m):
    # Caller reachability and PLT target resolution are checked again by
    # literals.py, using the same CFG traversal as the stack checker.
    confirm = 'n150_copy::confirmBootGrant'
    matches = 'n150_copy::PrepareDiagnostic::matchesGrant'
    rows = m.dis(confirm)
    pcs = m.pcs[confirm]
    _, reach = cfg(rows,pcs)
    win, _ = m.symbol(ANON+'sWindows')
    def target(name):
        return unique((i for i,r in enumerate(rows) if edge([r],name)), name+' call site')
    checked = target(matches)
    valid = target('n150_copy::validOffer')
    held = target(ANON+'ticketControl')
    require(checked < valid < held and edge(rows[:checked], 'mutex_lock')
            and edge(rows,'mutex_unlock') and rows[held-1]=='mov $0x1,%edi',
            'locked receipt validation or N150_VA_HOLDS missing')
    exact = unique((i for i,r in enumerate(rows) if f'# {win+0xa4:x} ' in r), 'attest remainingUs')
    require(f'# {win+0x44:x} ' in rows[exact-1] and '(%rip),%eax #' in rows[exact-1]
            and rows[exact].startswith('cmp %eax,') and rows[exact+1].startswith('jne '),
            'receipt does not bind issued remainder')
    # The loop advances a 16-bit index. 0x28 - 0x1a = 14 bytes = seven slots.
    slots = site(rows, 'movzwl 0x58(%rax),%ecx')
    require(rows[slots-2:slots] == ['lea -0x28(%r15),%rax','lea -0x1a(%r15),%rdx']
            and rows[slots+1]=='cmp %cx,0x92(%rax)' and rows[slots+2].startswith('jne ')
            and rows[slots+3:slots+5]==['add $0x2,%rax','cmp %rdx,%rax']
            and branch(rows[slots+5], 'jne', pcs[slots]) and slots+7==held,
            'missing validation of all seven slots')
    fail = rows[exact+1].split()[1]
    require(all(rows[i+1]=='test %al,%al' and rows[i+2].startswith('je '+fail+' <')
                for i in (checked,valid)) and rows[slots+2].startswith('jne '+fail+' <')
            and all(held not in reach(0,{i}) for i in (checked, valid, exact, slots, slots+5)),
            'hold path bypasses final grant checks')
    events = evidence(m,confirm,dict(matches=checked, valid=valid, echoTicket=exact,
                                    slots=slots, seventh=slots+5, holds=held))
    rows = m.dis(matches)
    pages = site(rows, 'cmpl $0x7,0x58(%rbx)')
    load = site(rows, 'cmpl $0x1,0x190(%rbx)')
    require(rows[load-6:load-3]==['mov 0x1c(%r14),%eax','lea -0x1(%rax),%edx','cmp $0x61a7f,%edx']
            and rows[load-2]=='cmp 0x20(%r14),%rax' and rows[load+2]=='cmpl $0x7,0x194(%rbx)'
            and rows[load+4]=='cmp 0x198(%rbx),%ecx' and rows[load+6]=='cmp %r13d,0x19c(%rbx)'
            and rows[load+7:load+14] == ['sete %r12b', 'cmp %r13d,%ecx', 'setb %al',
                'and %eax,%r12d', 'cmp $0x1ff,%r13d', 'setbe %al', 'and %eax,%r12d'],
            'receipt remainder, restore or index limit')
    reject = rows[pages+1].split()[1]
    require(rows[pages+1].startswith('jne ') and all(rows[load+i].startswith(op+' '+reject+' <')
            for i,op in [(-3,'ja'),(-1,'jae'),(1,'jne'),(3,'jne'),(5,'jne')]),
            'mismatched paths for invalid grant fields')
    return events + evidence(m,matches,dict(pages=pages, proofRemainder=load-4,
                        proofUntil=load-2, loads=load, restored=load+2, receiptIndex=load+4,
                        receiptLimit=load+6, indexBelow=load+9, limitBound=load+12, result=load+13))


def check_clock(k, m):
    sites = issued_clock(k) + vendor_clock(m) + mmio_clock(m) + confirm_clock(m)
    print('GGTT_V3_CLOCK=PASS ticket=48 remainder=44 offer=80 remainder=28 deadline=32 static_only')
    return sites


def check_display(e, name='device_open'):
    rows=e.dis(name)
    out,reach=cfg(rows,e.pcs[name])
    gets=list(e.lookups(rows,EXERCISE,'get_module'))
    puts=set(e.lookups(rows,EXERCISE,'put_module'))
    site=unique(gets,'exercise lookup')
    require(puts,'exercise put absent')
    enter, reg = unique(e.refs(rows,b'%sn150_route stage=exercise_enter end\n\0'),'tagged enter')
    denied,_ = unique(e.refs(rows,b'n150_session_refused stage=panel reason=invalid_or_changed\n\0'),'SID refusal')
    require(not list(e.refs(rows,b'n150_route stage=exercise_enter\n\0')), 'legacy untagged enter')
    require(reg=='rdi','bad enter format argument')
    def next_call(i):
        while len(out[i])==1:
            j=next(iter(out[i]))
            require(j>i,'unexpected branch before call')
            if rows[j].startswith('call '):
                return j
            i=j
        raise ValueError('missing unambiguous call')
    log=next_call(enter)
    badlog=next_call(denied)
    require(edge([rows[log]],'dprintf') and edge([rows[badlog]],'dprintf'), 'missing route or refusal log')
    callback=next_call(log)
    require(re.fullmatch(r'call \*0x18\(%r\w+\)', rows[callback]), 'wrong exercise callback slot')
    require({site,enter,denied,callback}<=reach(0),'dead exercise sites')
    require(all(callback not in reach(0,{i}) for i in (site,enter,log)), 'callback without tagged route')
    require(denied not in reach(0,{site}), 'refusal with no module')
    require(callback not in reach(denied), 'SID rejection reaches start')
    for origin in (callback, denied):
        require(puts & reach(origin), 'no put path')
        require(not any(not out[i] for i in reach(origin,puts)), 'exit bypasses put')
    require(not any(callback in reach(i) for i in out[callback]),'cycle through callback')
    # TL07 GCC x86_64. Bind the twice-read 43-byte tag, the output of
    # get_module and the selected module slot to this exact branch.
    pcs=e.pcs[name]
    once=unique((i for i,row in enumerate(rows) if '::sExerciseChecked>' in row
                 and row.startswith('cmpb $0x0,')), 'exercise checked guard')
    require(branch(rows[once+1],'je',pcs[site-7])
            and rows[site-7]=='mov -0xe0(%rbp),%rdi'
            and rows[site-6].startswith('movb $0x1,') and '::sExerciseChecked>' in rows[site-6]
            and edge([rows[site-5]],'n150_session_prefix')
            and rows[site-4]=='mov -0x138(%rbp),%rsi'
            and rows[site-2:site]==['movq $0x0,-0xc8(%rbp)','mov %al,-0xf0(%rbp)'],
            'missing once-only saved prefix')
    require(rows[site+2]=='mov %eax,-0xe8(%rbp)'
            and rows[site+5]=='mov -0xe8(%rbp),%r13d'
            and rows[site+15]=='test %r13d,%r13d'
            and branch(rows[site+16],'jne',pcs[once+2])
            and rows[site+17:site+19]==['movzbl -0xf0(%rbp),%r9d','test %r9b,%r9b']
            and rows[site+20]=='cmpb $0x0,-0xc0(%rbp)'
            and rows[site+22]=='mov %r15,%rdi'
            and edge([rows[site+23]],'n150_session_prefix')
            and rows[site+24]=='test %al,%al'
            and all(branch(rows[site+i],'je',pcs[denied]) for i in (19,21,25)),
            'panel SID gate or module status')
    require(rows[denied-11]=='mov -0x130(%rbp),%rax'
            and branch(rows[denied-10],'jmp',pcs[denied-5])
            and rows[denied-8:denied-6]==['add $0x1,%rax','cmp $0x2b,%rax']
            and branch(rows[denied-6],'je',pcs[enter-6])
            and rows[denied-5:denied-1]==['mov -0xe0(%rbp),%rdx','mov -0xd8(%rbp),%rcx',
                                        'movzbl (%rdx,%rax,1),%edx','cmp %dl,(%rcx,%rax,1)']
            and branch(rows[denied-1],'je',pcs[denied-8]), 'SID comparison loop')
    require(rows[enter-6:enter-4]==['mov -0xc8(%rbp),%rax','test %rax,%rax']
            and rows[enter-3]=='cmpq $0x0,0x18(%rax)'
            and rows[enter-4].startswith('je ') and rows[enter-4]==rows[enter-2]
            and rows[enter-1]=='mov -0xe0(%rbp),%rsi'
            and rows[callback-1:callback+1]==['mov -0xc8(%rbp),%rax','call *0x18(%rax)']
            and len(puts)==1 and rows[next(iter(puts))+1]=='test %eax,%eax',
            'unverified exercise object or release')
    for gate in (once,site-5,site+16,site+19,site+21,site+23,site+25,denied-1,denied-6):
        require(callback not in reach(0,{gate}), 'entry bypasses a session check')
    return dict(get=site,enter=enter,log=log,denied=denied,callback=callback,puts=sorted(puts))


def session_client(e, caller):
    rows = e.dis(caller)
    for fn in ('n150_session_matches', 'n150_session_prefix', 'n150_read_session'):
        if edge(rows, fn):
            rows = e.dis(fn)
    site = unique(e.lookups(rows, SID), caller+' SID lookup')
    guard = rows[site+1:site+5]
    require(guard[0] == 'test %rax,%rax' and guard[1].startswith('je ')
            and re.fullmatch(r'cmpq \$0x10,-0x[0-9a-f]+\(%rbp\)', guard[2])
            and guard[3].startswith('jne ') and guard[1].split()[1] == guard[3].split()[1],
            e.path.name+': missing 16-byte SID lookup in '+caller)
    print('KERNEL_SID_CLIENT', e.path.name, caller, 'v1 bytes=16')
    return site


def verify_ioctl(report, site, user):
    # Decode the compiler-generated switch for RENKU_N150_READ_SESSION.
    name = ANON+'reportControl'
    rows = report.dis(name)
    start = unique((i for i, row in enumerate(rows) if row == 'sub $0x4e313503,%ebx'),
                   'reportControl switch base')
    m = re.fullmatch(r'lea .*\(%rip\),%rdx # ([0-9a-f]+) .*', rows[start+3])
    require(m and rows[start+1] == 'cmp $0x5,%ebx' and rows[start+2].startswith('ja ')
            and rows[start+4:start+7] == ['movslq (%rdx,%rbx,4),%rax', 'add %rdx,%rax', 'jmp *%rax'],
            'unexpected reportControl switch')
    base = int(m[1], 16)
    slot = 0x4e313508 - 0x4e313503
    target = base + struct.unpack('<6i', report.ptr(base, 24))[slot]
    require(target == report.pcs[name][site-9] and rows[site-5] == 'cmp $0x18,%r14'
            and rows[site-4].startswith('jne ') and rows[site+7] == 'movabs $0x1800000001,%rdi'
            and rows[site+48] == 'mov $0x18,%edx' and edge([rows[site+51]], 'user_memcpy'),
            'session ABI or user copyout')
    ledger = user.dis('inspectLedger')
    sites = [i for i, v in enumerate(ledger) if v == 'mov $0x4e313508,%esi']
    require(len(sites) == 2 and all('mov $0x18,%ecx' in ledger[i-3:i]
            and edge(ledger[i+1:i+3], '__ioctl') for i in sites), 'session ioctl clients')
    i, reg = unique(user.refs(ledger, b'candidate_session_v1=%s\n\0'), 'session line')
    require(reg == 'rdx' and edge([ledger[i+3]], 'snprintf'), 'session line output')
    print('SID_IOCTL=0x4e313508 abi=1 size=24 dispatch+copyout ledger_reads=2')


def verify(folder):
    folder = Path(folder)
    kernel = Elf(folder/'kernel_x86_64')
    verify_kernel(kernel)
    mod = Elf(folder/'n150_offscreen_review')
    owner = Elf(folder/'n150_display_owner')
    gate_client(owner, 'screenLocked', 24)
    gate_client(mod, 'offerWindows', 32)
    gate_client(mod, 'mapWindow', 48)
    gate_client(mod, 'detachWindow', 56)
    check_clock(kernel, mod)
    control = ANON+'ticketControl'
    gate_client(mod, 'ticketControl', 40)
    for fn, op in (('claimWindow','xor %edi,%edi'), ('holdsWindow','mov $0x1,%edi'),
                   ('dropFirmware','mov $0x2,%edi')):
        rows = mod.dis(ANON+fn)
        at = unique((i for i,row in enumerate(rows)
                     if row.startswith(f'call {mod.function(control):x} <'+control+'(')),
                    fn+' control edge')
        require(rows[at-1] == op, fn+' control operation')
    print('KERNEL_GGTT_CONTROL=claim/holds/return exact selectors=0/1/2')
    base, size = mod.symbol(ANON+'kWindows')
    names = ('offerWindows', 'mapWindow', 'claimWindow', 'holdsWindow', 'detachWindow')
    require(size == 40 and all(mod.relative(base+i*8) == mod.function(ANON+fn)
                               for i, fn in enumerate(names)), 'unexpected provider table')
    provider = '\n'.join(mod.dis('n150_copy::windowProvider'))
    require(all(ANON+n in provider for n in ('sWindows>', 'kWindows>', 'inspectQualified(')),
            'unlinked GGTT provider')
    base, size = mod.symbol('gN150BootExercise')
    require(size == 40 and mod.ptr(mod.relative(base), len(EXERCISE)) == EXERCISE
            and mod.relative(base+16) == mod.function(ANON+'exerciseOps')
            and mod.relative(base+24) == mod.function(ANON+'launch')
            and mod.relative(base+32) == mod.function(ANON+'report'), 'boot exercise table mismatch')
    for fn in ('exerciseOps', 'launch', 'report'):
        session_client(mod, ANON+fn)
    rows=mod.dis(ANON+'launch')
    for stage in ('launch','profile','final'):
        fmt=('n150_session_refused stage='+stage+' reason=invalid_or_changed\n\0').encode()
        at,arg=unique(mod.refs(rows,fmt),'missing SID refusal '+stage)
        require(arg=='rdi' and edge(rows[at+1:at+6],'dprintf'),'SID logger '+stage)
    print('KERNEL_SID_REFUSALS=launch/profile/final')
    display = Elf(folder/'intel_extreme_n150_candidate')
    print('SID_PANEL_EDGE',check_display(display))
    session_client(display, 'device_open')
    report = Elf(folder/'n150_run002')
    report_site = session_client(report, ANON+'reportControl')
    verify_ioctl(report, report_site, Elf(folder/'n150-candidate-report'))
    print('DEVICE_OPEN_BOOT_EXERCISE=v1 slot_offset=24')
    print('BOOT_EDGES=PASS STATIC_ONLY')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('usage: boot-edges.py DIRECTORY_WITH_KERNEL_AND_NATIVE_ELFS')
    try:
        verify(sys.argv[1])
    except (OSError, ValueError, struct.error, sp.CalledProcessError) as error:
        sys.exit('BOOT_EDGES=FAIL '+str(error))
