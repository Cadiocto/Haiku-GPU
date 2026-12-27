#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""v4 compiler-specific static checks on unpacked x86-64 Live artifacts.
No target ELF is loaded or executed. This checks selected ABI edges and
instruction patterns, not runtime control flow or successful publication.
"""
from pathlib import Path
import hashlib
import re
import struct
import subprocess as sp
import sys

GATE = b'renku/n150/ggtt-gate/v4\0'
LEGACY = (b'renku/n150/ggtt-gate/v1\0', b'renku/n150/ggtt-gate/v2\0', b'renku/n150/ggtt-gate/v3\0')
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
        require(not any(old in self.raw for old in LEGACY), f'legacy boot item: {path.name}')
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
        # GCC emits C1 and C2 aliases with the same demangled constructor.
        if name == 'n150_copy::NativeTranslatedDma::NativeTranslatedDma':
            matches = set(matches)
        require(len(matches) == 1, f'{self.path.name}: expected one {name}, got {len(matches)}')
        return next(iter(matches))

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
                args = [row for row in rows[max(0, j-4):j] if row != 'mov %rsp,%rbp'][-3:]
                if (args[-1] == rows[i] and args[:2] == [f'mov ${length:#x},%edx', f'mov ${location:#x},%rsi']
                        and rows[j] == f'call {k.function("add_boot_item"):x} <add_boot_item>'):
                    return j
    raise ValueError(f'{name}: no exact add_boot_item of {key!r}')


def verify_kernel(k, fixture=False):
    table, size = k.symbol(NS+'sGgttService')
    names = ('mapGgtt', 'bindGgtt', 'allocateGgtt', 'controlGgtt', 'attachGgtt', 'detachGgtt', 'takeoverGgtt')
    targets = [k.function(NS+n) for n in names]
    require(size == 72 and len(set(targets)) == 7, 'invalid v4 table')
    require(struct.unpack('<II8Q', k.ptr(table, size)) == (4, 72, 0, *targets),
            'v4 slot/target mismatch or non-null permit')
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
        records = k.dis(NS+name)
        require(edge(records, 'delete_area') or (edge(records, NS+'closeVa')
                and edge(k.dis(NS+'closeVa'), 'delete_area')), 'missing VM release in '+name)
    require(k.symbol(NS+'state')[1] == 0x91950, 'kernel state size')
    print('KERNEL_GGTT_PUBLICATION=post_vm v4 bytes=72 permit=NULL map bind allocate control attach detach takeover')
    if fixture:
        return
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
            and any('cmpq $0x8ca000,' in r and '<n150_gate::state+0x11a8>' in r for r in after)
            and any(r.startswith('mov %rax,') and '<n150_gate::state+0xa0>' in r for r in after)
            and any(r.startswith('movq $0xffffffffffffffff,') and '<n150_gate::state+0xa0>' in r
                    for r in after), 'GOP inheritance guards/stores')
    print('KERNEL_EFI_HANDOFF=inventory+readback importedGop v1 retained-length and poison stores')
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


def cfg(rows, pcs, tails=()):
    idx = {pc:i for i,pc in enumerate(pcs)}
    require(len(idx)==len(rows), 'duplicate PC')
    out = {}
    for i, row in enumerate(rows):
        op = row.split()[0]
        dest = set()
        if op.startswith('j') and i not in tails:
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


CONTRACT = b'generic/n150_platform_46d4_contract/v5\0'
CLIENT = 'n150_copy::ggttGate'
WINDOWS = ('offerWindows', 'mapWindow', 'claimWindow', 'holdsWindow', 'detachWindow', 'neighbours')


class Trace:
    """Locate unique instructions, constrain neighbours and selected CFG paths."""
    def __init__(self, obj, name, tails=()):
        self.obj, self.name = obj, name
        self.r = obj.dis(name)
        self.pcs = obj.pcs[name]
        tails = [i for i, row in enumerate(self.r) if row in tails]
        self.out, self.reach = cfg(self.r, self.pcs, tails)
        self.live = self.reach(0)
        self.proof = {}

    def add(self, label, i):
        require(i in self.live, self.name+' unreachable '+label)
        require(label not in self.proof, 'duplicate evidence '+label)
        self.proof[label] = i
        return i

    def find(self, label, predicate, lo=0, hi=None):
        rows = self.r
        return self.add(label, unique((i for i in range(lo, len(rows) if hi is None else hi)
                                       if predicate(rows[i])), self.name+' '+label))

    def one(self, label, row, lo=0, hi=None):
        return self.find(label, lambda r:r == row, lo, hi)

    def call(self, target, lo=0, hi=None, label=None):
        return self.find(label or target, lambda r:edge([r], target), lo, hi)

    def var(self, label, symbol, delta, prefix, lo=0, hi=None, dest=''):
        va = self.obj.symbol(symbol)[0] + delta
        suffix = dest+' # '+format(va, 'x')+' <'+symbol+('+'+hex(delta) if delta else '')+'>'
        return self.find(label, lambda r:r.startswith(prefix) and r.endswith(suffix), lo, hi)

    def state(self, label, delta, prefix, *args, **kwargs):
        return self.var(label, NS+'state', delta, prefix, *args, **kwargs)

    def win(self, label, delta, prefix, *args, **kwargs):
        return self.var(label, ANON+'sWindows', delta, prefix, *args, **kwargs)

    def seq(self, label, i, *rows):
        for j, text in enumerate(rows):
            at = i+j
            require(0 <= at < len(self.r) and (self.r[at].startswith(text) if text.endswith(' ')
                    else self.r[at] == text), f'{self.name} {label}+{j} expected {text!r}')
            self.add(f'{label}.{j}', at)

    def jump(self, label, i, op, dest):
        require(branch(self.r[i], op, self.pcs[dest]), self.name+' '+label+' branch mismatch')
        self.add(label, i)

    def dominates(self, finish, guards=None, start=0):
        require(finish in self.reach(start), self.name+' unreachable target')
        if guards is None:
            guards = self.proof.values()
        for i in set(guards) - {finish}:
            require(finish not in self.reach(start, {i}),
                    f'{self.name}: {self.pcs[finish]:#x} bypasses {self.pcs[i]:#x}')

    def rejects(self, branch_site, finish, taken=True):
        targets = self.out[branch_site]
        require(len(targets) == 2, self.name+' missing refusal branch')
        bad = unique(targets - {branch_site+1}, 'refusal') if taken else branch_site+1
        require(finish not in self.reach(bad), self.name+' refusal reaches protected target')

    def result(self):
        sites = []
        seen = set()
        for label, i in self.proof.items():
            if i in seen:
                continue
            seen.add(i)
            where = self.obj.path.name+'/'+self.name+'/'+label
            print(f'GGTT_V4={where} pc={self.pcs[i]:#x} {self.r[i]}')
            sites.append((self.obj, self.name, i, where))
        return sites


def abi_guard(t, helper=False):
    at = t.add('lookup-v4', unique(t.obj.lookups(t.r, GATE), t.name+' lookup'))
    seq = t.r[at:at+11]
    require(len(seq)==11 and re.fullmatch(r'cmpq \$0x48,-0x[0-9a-f]+\(%rbp\)', seq[3]),
            t.name+' boot length')
    t.seq('abi', at+1, 'test %rax,%rax', 'je ', seq[3], 'jne ', 'cmpl $0x4,(%rax)',
          'jne ', 'cmpl $0x48,0x4(%rax)', 'jne ', 'cmpq $0x0,0x10(%rax)',
          'jne ' if helper else 'je ')
    if helper:
        t.seq('refuse', at+11, 'xor %eax,%eax')
        t.jump('null', at+2, 'je', at+12)
        t.jump('accept', at+10, 'jne', at+12)
        for i in (4, 6, 8):
            t.jump('reject'+str(i), at+i, 'jne', at+11)
        t.dominates(at+10, range(at, at+10))
    return at+10


def gate_client(e, caller, offset):
    t = Trace(e, ANON+caller, ('jmp *%rax',) if caller in ('ticketControl','screenLocked') else ())
    rows = t.r
    result = []
    inline = list(e.lookups(rows, GATE))
    if inline:
        last = abi_guard(t)
        start = inline[0]
    else:
        helper = Trace(e, CLIENT)
        abi_guard(helper, True)
        result += helper.result()
        start = last = t.call(CLIENT)
        if caller in ('park', 'screenLocked', 'offerWindows'):
            t.seq('nonnull', start+1, 'test %rax,%rax', 'je ')
            last += 2
    reverse = set()
    if caller in ('offerWindows', 'screenLocked'):
        for i in range(32, 64, 8):
            guard = t.one('slot'+str(i), f'cmpq $0x0,0x{i:x}(%rax)', last)
            if caller == 'screenLocked' and i == 32 and rows[guard+1].startswith('jne '):
                reverse.add(guard+1)
                t.jump('nonnull-allocation',guard+1,'jne',guard+4)
            else:
                t.seq('reject'+str(i), guard+1, 'je ')
    if caller in ('park', 'screenLocked'):
        load = t.find('load-slot', lambda r:r.startswith(f'mov {offset:#x}(%rax),%'), last, last+4)
        reg = rows[load].split(',')[-1]
        t.seq('check-slot', load+1, f'test {reg},{reg}', 'je ')
        invoke = t.one('transfer', 'call *'+reg, load)
    else:
        require(e.symbol(ANON+'sWindows')[1] == 472, 'sWindows ABI')
        if caller == 'offerWindows':
            t.win('issuer-save', 0x188, 'mov %rax,', last)
        else:
            issuer = t.win('issuer-load', 0x188, 'mov ', 0, start)
            reg = rows[issuer].split(' #')[0].split(',')[-1]
            test = t.one('issuer-presence', f'test {reg},{reg}', issuer+1, start)
            t.seq('issuer-null', test+1, 'je ')
            compare = t.find('issuer-compare', lambda r:r in (f'cmp %rax,{reg}', f'cmp {reg},%rax'), last)
            t.seq('issuer-refusal', compare+1, 'jne ')
            if caller == 'ticketControl':
                t.find('control-slot', lambda r:r in (f'mov {offset:#x}({reg}),%rax',
                       f'mov {offset:#x}(%rax),%rax'), compare)
                t.seq('control-check', compare+3,'test %rax,%rax','je ')
            else:
                t.win('issuer-reload', 0x188, 'mov ', compare, dest=',%rax')
        if caller == 'ticketControl':
            invoke = t.one('transfer', 'jmp *%rax', last)
        else:
            invoke = t.one('transfer', f'call *{offset:#x}(%rax)', last)
        t.win('ticket', 0xe8, 'lea ', last, invoke, dest=',%rdx' if caller=='offerWindows' else ',%rdi')
    t.dominates(invoke)
    for i in set(t.proof.values()):
        if rows[i].startswith(('je ', 'jne ')):
            t.rejects(i, invoke, i not in reverse)
    print(f'KERNEL_GGTT_CLIENT={caller} slot_offset={offset} v4 bytes=72')
    return result + t.result()


def provider(m,fixture=False):
    base, size = m.symbol(ANON+'kWindows')
    require(size == 48 and all(m.relative(base+i*8) == m.function(ANON+fn)
                               for i, fn in enumerate(WINDOWS)), 'unexpected provider table')
    linked = '\n'.join(m.dis('n150_copy::windowProvider'))
    require(all(ANON+n in linked for n in ('sWindows>', 'kWindows>', 'inspectQualified(')),
            'unlinked GGTT provider')
    sites = []
    for op, name in enumerate(('claimWindow','holdsWindow','dropFirmware','neighbours')):
        t = Trace(m, ANON+name)
        control = t.call(ANON+'ticketControl')
        t.seq('selector', control-1, 'xor %edi,%edi' if op==0 else f'mov $0x{op:x},%edi')
        t.dominates(control)
        sites += t.result()
    print('KERNEL_GGTT_CONTROL=claim/holds/return/neighbours selectors=0/1/2/3 provider=48')
    if not fixture:
        return sites + live_provider(m)
    t = Trace(m, MMIO+'ioInvalidate')
    shadow = t.call(MMIO+'shadowIntact')
    guard = t.one('neighbours-guard','cmpq $0x0,0x28(%rax)',shadow)
    t.seq('neighbours-enabled',guard+1,'je ','mfence','mov 0x380(%rbx),%rax','mov 0x270(%rbx),%rdi',
          'call *0x28(%rax)','test %al,%al','jne ')
    t.dominates(guard+5, (shadow,guard,guard+1,guard+2,guard+3,guard+4))
    return sites + t.result()


def platform_chain(m, p,fixture=False):
    profile, size = m.symbol('gN150VendorProfile')
    vendor_name = b'generic/n150_offscreen_review/candidate_46d4_profile/v4\0'
    require(size == 32 and m.ptr(m.relative(profile),len(vendor_name)) == vendor_name
            and m.relative(profile+24) == m.function(ANON+'qualified'), 'profile v4 table')
    table, size = p.symbol(ANON+'sContract')
    mods, n = p.symbol('modules')
    require(size==96 and n==32 and p.relative(mods)==table
            and p.ptr(p.relative(table),len(CONTRACT))==CONTRACT
            and p.relative(table+16)==p.function(ANON+'ops')
            and p.relative(table+56)==p.function(ANON+'translation'), 'platform v5 table')
    if not fixture:
        return live_platform(m,p)
    t = Trace(m, ANON+'qualified')
    get = t.add('contract-lookup',unique(m.lookups(t.r,CONTRACT,'get_module'),'platform contract'))
    t.seq('contract-status',get+1,'test %eax,%eax','jne ')
    guard = t.one('translation-guard','cmpq $0x0,0x38(%rdx)',get)
    t.seq('translation-nonnull',guard+1,'je ')
    t.call('n150_copy::valid46d4')
    use = t.one('translation-invoke','call *0x38(%rax)',guard)
    t.seq('translation-status',use+1,'test %eax,%eax','je ')
    t.dominates(use, (get,get+1,get+2,guard,guard+1,t.proof['n150_copy::valid46d4']))
    t.rejects(get+2,use)
    t.rejects(guard+1,use)
    t.one('handoff-address','lea -0xa8(%rbp),%r13',get,use)
    t.seq('handoff-arg',use-1,'mov %r13,%rdi')
    t.seq('cookie',use+6,'mov -0xa8(%rbp),%rdx','test %rdx,%rdx','je ')
    for i in range(1,15):
        t.seq('handoff-slot'+str(i),use+7+2*i,f'cmpq $0x0,-0x{0xa8-8*i:x}(%rbp)',
              'jne ' if i == 14 else 'je ')
    t.var('contract-save',ANON+'sContract',0,'mov %rcx,',use)
    dest = t.one('profile-handoff','lea 0x20(%r15),%rdi', use)
    t.seq('handoff-copy',dest+1,'mov $0x1e,%ecx','mov %r13,%rsi',COPY)
    t.dominates(dest+3)
    t.rejects(use+2,dest,False)
    t.rejects(use+8,dest)
    for i in range(1,15):
        t.rejects(use+8+2*i,dest,i != 14)
    sites = t.result()
    sites += translation_slots(p)
    t = Trace(m,'n150_copy::NativeTranslatedDma::NativeTranslatedDma')
    dest = t.one('handoff-destination','lea 0x38(%rbx),%rdi')
    t.seq('copy-all-slots',dest+1,'mov $0x1e,%ecx','lea 0x10(%rbp),%rsi',COPY)
    t.dominates(dest+3)
    sites += t.result()
    t = Trace(m, 'n150_copy::NativeTranslatedDma::parkForCachePolicy')
    enter = t.call('n150_copy::NativeTranslatedDma::enter')
    t.seq('entered',enter+1,'test %al,%al','je ')
    use = t.one('park-invoke','call *0x58(%rbx)')
    t.seq('cache-no-retired',use-3,'xor %ecx,%ecx')
    t.seq('park-cookie',use-2,'mov 0x38(%rbx),%rdi','mov %r12,%rsi')
    t.seq('park-guard',use+1,'test %al,%al','je ')
    t.seq('parked-check',use+3,'mov 0x38(%rbx),%rdi','mov %r12,%rsi','call *0x48(%rbx)',
          'test %al,%al','je ')
    t.dominates(use+7)
    t.rejects(enter+2,use)
    t.rejects(use+2,use+5)
    sites += t.result()
    t = Trace(p, ANON+'park')
    begin = t.call('n150_copy::NativeEnginePark::begin')
    t.one('save-token','mov %rcx,%r13',0,begin)
    t.one('purpose','mov %edx,%r12d',0,begin)
    t.one('save-epoch','mov %rsi,-0x48(%rbp)',0,begin)
    t.seq('begin-token',begin-7,'mov -0x48(%rbp),%rdx','mov %r13,%r9')
    t.var('stage',ANON+'sParkStage',0,'mov %ebx,',begin-1,begin)
    t.seq('began',begin+2,'mov %eax,%r13d','test %al,%al','jne ')
    t.var('reference', ANON+'sReference',0,'lea ',0,begin,dest=',%r15')
    t.var('same-cycle', ANON+'sCycle',0,'cmp %r15,',begin)
    t.var('no-recovery', ANON+'sRecovery',0,'or ',begin,dest=',%r12d')
    t.var('work', ANON+'sWork',0,'cmpl $0x0,',begin,t.call('n150_copy::NativeEnginePark::held',begin,label='held-bound'))
    for name, op in (('same-cycle','jne '),('no-recovery','jne '),('work','je ')):
        t.seq(name+'-reject',t.proof[name]+1,op)
    allowed = t.call(ANON+'admissible',t.proof['work'])
    t.seq('admissible-guard',allowed+1,'test %al,%al','je ')
    held = t.call('n150_copy::NativeEnginePark::held',allowed)
    t.seq('held-all',held-2,'mov $0x1,%esi')
    t.seq('held-guard',held+1,'test %al,%al','je ')
    transfer = t.one('takeover','call *%r10',held)
    for field,off,reg in (('bar0',0,'rsi'), ('bar2-base',0x10,'rcx'), ('bar2-size',0x18,'r8'),
                          ('stolen-base',0x20,'rax'), ('stolen-size',0x28,'rdx'),
                          ('active-offset',0x40,'rcx'), ('active-size',0x48,'rbx'),
                          ('ggc',0x402,'esi')):
        t.var(field, ANON+'sScan',off,'movzwl ' if off==0x402 else 'mov ',held,transfer,dest=',%'+reg)
    t.var('engines',ANON+'sStatus',0x1c,'mov ',held,transfer,dest=',%r9d')
    for reg in ('rbx','rcx','rdx','rax'):
        t.one('push-'+reg,'push %'+reg,held,transfer)
    t.one('epoch','mov -0x48(%rbp),%rdi',held,transfer)
    t.one('ggc-argument','mov %esi,%edx',held,transfer)
    t.dominates(transfer)
    for i in t.proof.values():
        if t.r[i].startswith(('je ','jne ')):
            t.rejects(i,transfer, i!=begin+4)
    print('PLATFORM_V5_CHAIN=qualified translation+56 handoff.park+32 engine begin held takeover+64')
    return sites + t.result()


def takeover(k):
    t = Trace(k, NS+'takeoverGgtt')
    admitted = t.state('admitted',0xb9,'cmpb $0x0,')
    begin = t.call(NS+'GgttLock::working',0,admitted,'first-lock')
    t.seq('first-working',begin+1,'test %al,%al','jne ')
    first = t.state('owner-absent',0x180,'cmpq $0x0,')
    fresh = t.state('attempt-absent',0xba,'cmpb $0x0,')
    phase = t.state('phase',0x1198,'or ')
    t.seq('admission-guard',admitted+1,'je ')
    t.seq('first-guard',first+1,'jne ')
    t.seq('fresh-guard',fresh+1,'jne ')
    t.seq('engine-and-ggc',phase+2,'jne ','mov %r15d,%eax','not %eax','test $0x7,%al','jne ',
          'cmp $0x1f,%r15d','ja ','cmp $0xfffe,%r13d','ja ','not %r13d','and $0xc0,%r13b','jne ')
    table = t.state('table-base',0,'mov ')
    t.seq('BAR0',table+2,'sub $0x800000,%rax','cmp %rcx,%rax','jne ')
    bar = t.state('aperture-base',0x1938,'mov ')
    t.seq('BAR2-base',bar+2,'cmp %r14,%rax','jne ')
    size = t.state('aperture-size',0x1940,'mov ')
    t.seq('BAR2-size',size+2,'cmp %rax,%r15','jne ','cmp $0x7ffffff,%r15','jbe ',
          'mov %r14,%rax','lea -0x1(%r15),%rdx','or %r15,%rax','test %rax,%rdx','jne ')
    physical = t.state('physical',0x11a0,'mov ')
    t.seq('active-offset',physical+1,'sub %r14,%rax','cmp %rax,%rbx','jne ')
    length = t.state('active-size',0x11a8,'cmp %rax,')
    t.seq('stolen',length+1,'jne ','mov 0x10(%rbp),%r13','test %r13,%r13','je ',
          'mov 0x18(%rbp),%r14','lea -0x1(%r14),%rax','cmp $0x1fffffff,%rax','ja ',
          'mov %r13,%rax','or %r14,%rax','test $0xfff,%eax','jne ',
          'mov $0x1,%eax','shl $0x27,%rax','sub %r14,%rax','cmp %r13,%rax','jb ')
    inventory = t.state('backing-count',0x1590,'mov ')
    t.seq('backing-size',inventory+2,'cmp %r12d,%esi','je ')
    start = t.state('seal-start',0xa8,'mov ')
    t.seq('left-guard',start+2,'shl $0x9,%r12','cmp $0xffffff,%r12','jbe ')
    t.state('seal-size',0xb0,'mov ')
    inherited = t.state('inherited',0xa0,'add ')
    t.seq('active-guard',inherited+1,'add $0x200000,%rbx','shl $0x9,%r13','cmp %rbx,%r12',
          'jb ','test %r13,%r13','je ','lea 0x200000(%r12,%r13,1),%rax')
    end = t.state('right-guard',0x1940,'cmp %rax,')
    t.seq('right-edge',end+1,'jb ')
    final = t.call(NS+'GgttLock::working',end,label='final-lock')
    t.seq('final-working',final+2,'test %al,%al','je ')
    for name, off, reg in (('owned-base',0x170,'r12'),('owned-size',0x178,'r13'),
                           ('stolen-base',0x160,'rax'),('stolen-size',0x168,'rdx'),
                           ('token',0x180,'rax'),('epoch',0x188,'rax')):
        commit = t.state(name,off,'mov %'+reg+',',final)
    t.dominates(commit)
    for i in t.proof.values():
        if t.r[i].startswith(('je ','jne ','ja ','jb ','jbe ')) and i != inventory+3:
            t.rejects(i,commit,i != begin+2)
    t.seq('backing-ranges',inventory+4,'mov 0x1598(%rax),%rdx','cmp %r13,%rdx','jb ',
          'mov 0x15a0(%rax),%rcx','cmp %rcx,%r14','jb ','mov %r14,%rdi','sub %r13,%rdx',
          'add $0x10,%rax','sub %rcx,%rdi','cmp %rdx,%rdi','jb ','inc %r12d')
    t.jump('backing-loop',inventory+17,'jmp',inventory+2)
    for i in (6,9,15):
        t.rejects(inventory+i,commit)
    print('KERNEL_TAKEOVER=engine-mask GGC BAR0 BAR2 active stolen backing guards epoch token')
    return t.result()


def issued_clock(k):
    t = Trace(k,ALLOC)
    state, _ = k.symbol(NS+'state')
    release = t.find('inventory-close',lambda row:edge([row],NS+'closeVa') or edge([row],'delete_area'))
    a = t.call('system_time',0,release,'start')
    b = t.call('system_time',release,label='final')
    t.one('deadline-arg','mov %rsi,%r12',0,a)
    t.one('ticket-arg','mov %rdx,%rbx',0,a)
    t.one('zero-ticket-size','mov $0x28,%ecx',0,a)
    t.one('zero-ticket','rep stos %eax,%es:(%rdi)',0,a)
    t.state('one-attempt',0xba,'cmpb $0x0,')
    t.state('attempt-latch',0xba,'movb $0x1,')
    epoch = t.state('epoch',0x188,'cmp %r15,')
    t.seq('epoch-check',epoch+1,'jne ')
    token = t.state('owner',0x180,'mov ',dest=',%r13')
    t.seq('owner-nonzero',token+1,'test %r13,%r13','je ',f'mov $0x{state+0x50:x},%rdi')
    t.seq('owner-equal',token+5,'cmp %rax,%r13','jne ')
    t.seq('initial',a+1,'mov %rax,-0x40(%rbp)','cmp %r12,%rax','jae ','test %rax,%rax',
          'je ','mov %r12,%rdx','sub %rax,%rdx','cmp $0x61a80,%rdx','ja ','test %r12,%r12','js ')
    t.call(NS+'mapGgttPage',a,release)
    t.seq('closed',release+1,'test %eax,%eax','jne ',f'mov $0x{state+0x68:x},%rdi')
    t.seq('area-cleared',release+5,'test %eax,%eax','jne ')
    require(b == release+7, 'timing of post-close sample')
    t.seq('last-stamp',b+2,'mov %rax,%r15')
    work = t.call(NS+'GgttLock::working',b)
    t.seq('still-working',work+2,'test %al,%al','jne ')
    last = t.one('monotonic','cmp -0x40(%rbp),%r15',work)
    t.jump('working-edge',work+3,'jne',last)
    t.jump('backwards',last+1,'jb',last+4)
    t.seq('deadline',last+2,'cmp %r12,%r15')
    done = t.one('issued', 'cmpl $0x9,0x28(%rbx)')
    t.jump('within-budget',last+3,'jb',done)
    t.seq('budget-refusal',last+4,'movl $0x7,0x28(%rbx)')
    t.seq('residue',done+1,'jne ','sub %r15d,%r12d',f'mov $0x{state+0x50:x},%rdi',
          'mov %r12d,0x2c(%rbx)')
    copy = t.one('ticket-copy',COPY)
    t.seq('issue',copy-7,'mov $0x28,%ecx','mov %rbx,%rsi','shl $0x20,%rax','or $0x1,%rax',
          'mov %rax,0x8(%rbx)', f'mov $0x{state+0xc0:x},%rax','mov %rax,%rdi')
    seal = t.state('issued-phase',0x1198,'movl $0x1,',copy)
    t.dominates(seal, set(t.proof.values())-{last+4})
    for i in t.proof.values():
        if t.r[i].startswith(('je ','jne ','ja ','js ','jae ','jb ')):
            t.rejects(i,copy,i not in (work+3,last+3))
    scan = t.call(NS+'firstFit',a,release)
    t.seq('scan-arguments',scan-4,'lea -0x40(%rbp),%rdx','mov %rbx,%r8','mov %r12,%rcx','mov %r14,%rdi')
    t.seq('scan-status',scan+1,'mov %eax,0x28(%rbx)')
    t.dominates(release,(scan+1,),scan)
    sites = t.result()
    t = Trace(k, NS+'firstFit')
    now = t.call('system_time')
    t.seq('sample-mask',now-10,'test $0x1f,%bl')
    t.jump('sample-cadence',now-9,'jne',now+8)
    t.seq('double-read',now+13,'mov (%rax),%r9','mov (%rax),%rax','incl 0x10(%r15)')
    t.seq('stable',now+26,'cmp %rax,%r9','je ','incl 0x90(%r15)','mov $0x4,%eax')
    base = state + 0x190 - 2**64
    t.one('baseline-write',f'mov %r9,{base:#x}(,%rbx,8)')
    t.one('baseline-read',f'mov {base:#x}(,%rdx,8),%rdx')
    t.one('four-contiguous','cmp $0x4,%r13d')
    t.one('minimum-seven','cmpl $0x6,-0x78(%rbp)')
    t.seq('per-32-entries',now+2,'cmp (%rdi),%rax','jb ')
    t.seq('cutoff',now+5,'cmp %rsi,%rax','jae ','mov %rax,(%rdi)')
    status = t.one('expired','mov $0x7,%eax')
    t.jump('clock-regressed',now+3,'jb',status)
    t.jump('clock-expired',now+6,'jae',status)
    filter_at = t.one('present-or-local','test $0x3,%r9d')
    t.seq('exclude-511',filter_at-5,'cmp $0x1ff,%rbx')
    t.jump('eligible-index',filter_at-4,'jne',filter_at)
    t.seq('exclude-flags',filter_at+1,'jne ')
    reserved = t.call(NS+'intersects',filter_at)
    t.seq('exclude-stolen',reserved+2,'test %al,%al','jne ')
    t.one('slot-three','mov %ax,0x1a(%r15,%rcx,2)')
    for off in (0x22,0x24,0x26):
        t.one('contiguous'+str(off),f'mov %ax,0x{off:x}(%r15)')
    slots = t.one('slot-load','movzwl 0x1a(%r15,%rax,1),%edx')
    t.seq('original',slots+3,'mov %rdx,0x30(%r15,%rax,4)')
    t.seq('reread',slots+12,'mov (%rcx),%rcx','cmp %rcx,%rdx','jne ','add $0x2,%rax','cmp $0xe,%rax')
    t.jump('seven-originals',slots+17,'jne',slots)
    t.seq('scan-issued',slots+18,'mov $0x9,%eax')
    t.dominates(slots+18,(slots,slots+3,slots+14,slots+17))
    return sites + t.result()


def ticket_proof(k):
    state = k.symbol(NS+'state')[0]
    t = Trace(k, NS+'exactGrant')
    issued = t.one('issued','cmpl $0x9,0x28(%rdi)')
    t.state('epoch',0xc0,'mov ',dest=',%rcx')
    compare = t.state('remaining',0xec,'cmp ',dest=',%edx')
    t.seq('nonzero',compare-3,'mov 0x2c(%rdi),%edx','test %edx,%edx','je ')
    t.seq('equal',compare+1,'jne ')
    serial = t.state('serial',0xc8,'cmp ',dest=',%rax')
    t.seq('serial-equality',serial+1,'jne ')
    page = t.state('page',0xd8,'mov ')
    t.seq('page-equality',page+1,'cmp %ax,0x18(%rdi)','jne ')
    counts = t.state('counts',0xd0,'mov ')
    t.seq('both-counts',counts+1,'cmp %rax,0x10(%rbx)','jne ')
    t.state('owner-epoch',0x188,'cmp %rax,')
    t.one('serial-high','shl $0x20,%rax')
    t.one('serial-low','or $0x1,%rax')
    check = t.call('memcmp')
    t.seq('scan',check-3,'lea 0x68(%rbx),%rdi','mov $0x38,%edx',f'mov $0x{state+0x128:x},%rsi')
    t.seq('scan-guard',check+1,'test %eax,%eax','jne ','xor %eax,%eax')
    slot, orig = (state+i-2**64 for i in (0xda,0xf0))
    loop = check+4
    t.seq('seven',loop,f'mov {slot:#x}(%rax),%si','cmp %si,0x1a(%rbx,%rax,1)','jne ',
          f'mov {orig:#x}(,%rax,4),%rcx','cmp %rcx,0x30(%rbx,%rax,4)','jne ',
          'add $0x2,%rax','cmp $0xe,%rax')
    t.jump('loop',loop+8,'jne',loop)
    t.seq('success',loop+9,'mov $0x1,%al')
    t.dominates(loop+9)
    for i in (issued+1,compare-1,compare+1,serial+1,page+2,counts+2,check+2,loop+2,loop+5):
        t.rejects(i,loop+9)
    sites = t.result()
    t = Trace(k, NS+'mapTicket')
    exact = t.call(NS+'exactGrant')
    t.seq('valid-ticket',exact+1,'test %al,%al','je ')
    phase = t.state('reserved',0x1198,'cmpl $0x1,')
    t.seq('reserved-only',phase+1,'jne ')
    consumed = t.state('consumed',0x60,'cmpl $0x1,')
    t.seq('one-attempt',consumed+1,'jne ','movzwl 0x18(%r13),%ebx','shl $0xc,%rbx')
    mapping = t.call(NS+'mapGgttPage')
    t.dominates(mapping,(exact+1,exact+2,phase,phase+1,consumed,consumed+1),exact)
    for i in (exact+2,phase+1,consumed+1):
        t.rejects(i,mapping)
    sites += t.result()
    t = Trace(k, CONTROL)
    exact = t.call(NS+'exactGrant')
    t.seq('exact-grant',exact+2,'test %al,%al','je ')
    at = t.one('neighbours','cmp $0x3,%r12d')
    t.seq('neighbours-selector',at+1,'jne ')
    t.state('claimed-phase',0x1198,'cmpl $0x2,',at+2,at+3)
    t.seq('neighbours-phase',at+3,'jne ')
    claim = t.state('claim',0x1198,'movl $0x2,')
    split = t.one('relaxed','mov $0x1,%esi',at,at+12)
    strict = t.one('strict','xor %esi,%esi',claim-10,claim)
    before = t.call(NS+'pageMatches',split,strict,'check-neighbours')
    all_words = t.call(NS+'pageMatches',strict,label='check-all')
    t.seq('check-neighbours-result',before+1,'test %al,%al','jne ')
    t.seq('check-all-result',all_words+1,'test %al,%al','je ')
    t.dominates(before,(exact,exact+3,at,at+1,at+2,at+3,split))
    t.dominates(claim,(exact,exact+3,strict,all_words,all_words+2))
    t.rejects(all_words+2,claim)
    sites += t.result()
    t = Trace(k, NS+'detachGgtt')
    exact = t.call(NS+'exactGrant')
    phase = t.one('claimed','cmp $0x2,%eax')
    close = t.call(NS+'closeVa')
    restore = t.call(NS+'pageMatches')
    t.jump('claimed-check',phase+1,'je',restore-2)
    t.seq('no-exceptions',restore-2,'xor %esi,%esi',f'mov $0x{state:x},%rdi')
    t.seq('restored',restore+1,'test %al,%al','jne ')
    t.dominates(close,(exact,phase,phase+1))
    t.dominates(close,(restore,restore+1,restore+2),restore-2)
    t.rejects(restore+2,close,False)
    sites += t.result()
    t = Trace(k, NS+'pageMatches')
    compare = t.one('baseline','cmp 0x190(%rbx,%rax,8),%rdx')
    t.seq('writable',compare-4,'mov 0x1190(%rbx),%rcx','xor %eax,%eax','lea (%rcx,%rax,8),%rdx',
          'mov (%rdx),%rdx')
    t.seq('exceptions',compare+1,'je ','test %r12b,%r12b','je ','xor %edx,%edx',
          'movzwl 0xda(%rbx,%rdx,2),%esi','cmp %eax,%esi','je ','inc %rdx','cmp $0x7,%rdx')
    t.jump('exception-loop',compare+10,'jne',compare+5)
    t.seq('page-size',compare+12,'inc %rax','cmp $0x200,%rax')
    t.jump('page-loop',compare+14,'jne',compare-2)
    t.seq('success',compare+15,'mov $0x1,%al')
    t.rejects(compare+3,compare+15)
    require(compare+15 not in t.reach(compare+11), 'unmatched PTE accepted')
    print('KERNEL_TICKET_PROOF=epoch owner remainder serial index counts scan slots original page=512')
    return sites+t.result()


def vendor_clock(m):
    t = Trace(m, OFFER)
    call = t.one('allocate','call *0x20(%rax)')
    t.one('offer-address','mov %r9,-0x38(%rbp)',0,call)
    t.seq('offer-argument',call-6,'mov -0x38(%rbp),%rsi')
    t.seq('deadline',call-2,'mov 0x20(%rsi),%rsi')
    t.win('deadline-save',0x48,'mov %rsi,',call-1,call)
    t.win('ticket-argument',0xe8,'lea ',call-5,call,dest=',%rdx')
    t.seq('save-result',call+2,'mov %eax,%edx')
    t.win('ticket-counts',0xf8,'mov ',call,dest=',%rax')
    t.win('grant-counts',0x68,'mov %rax,',call)
    scan = t.win('scan-destination',0xb0,'lea ',call,dest=',%rax')
    t.seq('scan-size',scan-2,'mov $0xe,%ecx')
    t.seq('scan-copy',scan+1,'lea 0xa0(%rax),%rsi','mov %rax,%rdi',COPY)
    t.seq('originals',scan+4,'lea 0x68(%rax),%rsi','sub $0x38,%rax','mov $0xe,%ecx','mov %rax,%rdi')
    t.win('ticket-serial',0xf0,'mov ',scan,scan+9,dest=',%rax')
    t.seq('first-copy',scan+9,COPY,'mov -0x38(%rbp),%rdi','mov $0x30,%ecx')
    t.win('grant-serial',0x50,'mov %rax,',call)
    get = t.win('ticket-remains',0x114,'mov ',call,dest=',%eax')
    t.win('offer-remains',0x44,'mov %eax,',get+1,get+2)
    t.win('offer-source',0x28,'lea ',get+2,get+3,dest=',%rax')
    first = get+4
    t.seq('offer',get+3,'mov %rax,%rsi',COPY,'test %dl,%dl','je ')
    t.win('issued',0x110,'cmpl $0x9,',first+3,first+4)
    t.win('serial',0xf0,'cmpq $0x0,',first+5,first+6)
    t.win('owner',0xe8,'cmp ',first+7,first+8,dest=',%rbx')
    for delta,op in ((4,'jne '),(6,'je '),(8,'jne ')):
        t.seq('grant-guard'+str(delta),first+delta,op)
    # Two overlapping 8-byte loads at offsets 0 and 6 move seven uint16 slots.
    t.win('index',0x100,'mov ',first,dest=',%edx')
    t.win('count',0x30,'movw $0x1,',first)
    t.win('index-forward',0x32,'mov %dx,',first)
    first_load = t.win('slots-0-3',0x102,'mov ',first,dest=',%rdx')
    t.win('forward-0-3',0x58,'mov %rdx,',first_load+1,first_load+2)
    t.win('slots-3-6',0x108,'mov ',first_load+2,first_load+3,dest=',%rdx')
    t.win('forward-3-6',0x5e,'mov %rdx,',first_load+3,first_load+4)
    t.one('final-dst','mov -0x38(%rbp),%rdi',first)
    t.one('final-src','mov %rax,%rsi',first)
    t.one('final-size','mov $0x30,%ecx',first)
    success = t.one('final-copy',COPY,first+1)
    t.dominates(success)
    for i in (2,4,6,8):
        t.rejects(first+i,success)
    valid = t.call('n150_copy::validOffer',success)
    t.seq('validated',valid+1,'test %al,%al','je ')
    sites = t.result()
    t = Trace(m, 'n150_copy::validOffer')
    clock = t.one('remainder','mov 0x1c(%r14),%eax')
    t.seq('grant-clock',clock+1,'lea -0x1(%rax),%edx','cmp $0x61a7f,%edx','ja ',
          'mov 0x20(%r14),%rdx','cmp %rdx,%rax','jae ','test %rdx,%rdx','js ','xor %eax,%eax')
    at = clock+10
    t.seq('original-and-slot',at,'mov 0x50(%r14,%rax,8),%rdx','mov %eax,%r8d',
          'and $0x3,%edx','jne ','mov 0x30(%r14,%rax,2),%cx','cmp $0x1fe,%cx','ja ',
          'cmp $0x3,%rax','jbe ','movzwl 0x36(%r14),%r9d','movzwl %cx,%edi',
          'lea -0x3(%r9,%rax,1),%r9d','cmp %r9d,%edi','je ')
    t.seq('distinct',at+15,'inc %rdx','cmp 0x2e(%r14,%rdx,2),%cx','je ',
          'cmp %r8d,%edx','jb ','inc %rax','cmp $0x7,%rax')
    t.jump('seven-slots',at+22,'jne',at)
    for i in (clock+3,clock+6,clock+8,at+3,at+6,at+17):
        t.rejects(i,at+22)
    return sites + t.result()


def mmio_clock(m):
    t = Trace(m, CHOOSE)
    start = t.call('system_time')
    t.one('previous','mov 0x378(%r12),%r13',0,start)
    t.seq('start',start+1,'lea -0xf0(%rbp),%rdi','mov $0x30,%ecx','mov %rax,%rdx',
          'mov %rax,0x370(%r12)','mov %rax,0x378(%r12)','xor %eax,%eax','rep stos %eax,%es:(%rdi)',
          'lea -0x1(%rdx),%rax','movabs $0x7ffffffffff9e57e,%rcx','cmp %rax,%rcx','setb %al',
          'cmp %r13,%rdx','setb %cl','or %cl,%al','jne ')
    timeline = t.one('timeline','mov 0x3c0(%r12),%rcx')
    t.seq('floor',timeline+1,'test %rcx,%rcx','je ','cmp (%rcx),%rdx','jb ','mov %rdx,(%rcx)',
          'mov 0x370(%r12),%rsi','cmpq $0x0,0x18(%rbp)','lea 0x61a80(%rsi),%rdx',
          'mov %rdx,-0xd0(%rbp)')
    t.jump('optional-floor',timeline+2,'je',timeline+6)
    offer = t.one('offer','call *%r10')
    t.seq('provider',offer-18,'mov 0x18(%rbp),%rsi','mov (%rsi),%r10','test %r10,%r10','je ',
          'cmpq $0x0,0x8(%rsi)','je ','cmpq $0x0,0x10(%rsi)','je ','cmpq $0x0,0x18(%rsi)','je ')
    t.seq('offer-arg',offer-6,'lea -0xf0(%rbp),%r9')
    t.dominates(offer, set(t.proof.values()) - {timeline+3,timeline+4,timeline+5})
    # The receipt clock path is conditional on a returned allocation string.
    allocation = t.one('allocation','mov -0xa8(%rbp),%rdx')
    t.seq('provider-result',allocation+3,'test %al,%al','je ','movzwl -0xe8(%rbp),%r13d',
          'test %r13w,%r13w','je ','test %rdx,%rdx','je ','mov 0x370(%r12),%rax',
          'lea 0x61a80(%rax),%rdx','cmp %rdx,-0xd0(%rbp)')
    residue = t.one('remaining','mov -0xd4(%rbp),%edx')
    t.jump('echo',allocation+13,'je',residue)
    t.seq('derived-floor',residue+1,'lea -0x1(%rdx),%ecx','cmp $0x61a7f,%ecx','ja ',
          'sub %rdx,%rax','add $0x61a80,%rax','mov %rax,0x378(%r12)')
    mapping = t.one('writable','call *0x8(%rax)')
    first = t.call(SAMPLE,0,mapping,'before-map')
    t.seq('valid-sample',first+1,'test %al,%al','je ')
    valid = t.call('n150_copy::validOffer',residue,mapping)
    t.seq('validated',valid+1,'dec %al','jne ')
    t.dominates(mapping,(start,start+15,timeline,timeline+9,valid,valid+2,first,first+2))
    t.dominates(first, range(allocation+11,allocation+14),allocation+10)
    t.dominates(first, range(residue,residue+7),allocation+10)
    require(residue in t.reach(offer), 'no clock echo after provider')
    for at in (start+15,timeline+4,residue+3,first+2,valid+2):
        t.rejects(at,mapping)
    t.rejects(allocation+13,mapping,False)
    claim = t.one('claim','call *0x10(%rax)',mapping)
    sample = t.call(SAMPLE,claim-14,claim,'before-claim')
    t.seq('claim-clock',sample+1,'test %al,%al','je ')
    t.dominates(claim,(mapping,sample,sample+2))
    t.rejects(sample+2,claim)
    sites = t.result()
    t = Trace(m, SAMPLE)
    now = t.call('system_time')
    t.seq('search',now+1,'test %rax,%rax','jle ','cmp 0x378(%rbx),%rax','jb ','mov %rax,%rdx',
          'sub 0x370(%rbx),%rdx','cmp $0x61a7f,%rdx','ja ','mov 0x3c0(%rbx),%rdx',
          'test %rdx,%rdx','je ','cmp (%rdx),%rax','jb ','mov %rax,(%rdx)','mov $0x1,%dl')
    t.jump('no-floor',now+11,'je',now+15)
    for i in (2,4,8,13):
        t.rejects(now+i,now+15)
    t.seq('poison',now+17,'or $0xffffffffffffffff,%rax','xor %edx,%edx','mov %rax,0x378(%rbx)')
    return sites+t.result()


def confirm_clock(m):
    matches = 'n150_copy::PrepareDiagnostic::matchesGrant'
    t = Trace(m,'n150_copy::confirmBootGrant')
    lock = t.call('mutex_lock')
    t.win('claimed',0x1d0,'mov ',dest=',%al')
    t.win('one-map',0x24,'cmpl $0x1,')
    t.win('grant-address',0x28,'lea ',dest=',%r13')
    checked = t.call(matches)
    valid = t.call('n150_copy::validOffer')
    for name,i in (('matches',checked),('valid',valid)):
        t.seq(name,i+1,'test %al,%al','je ')
    t.win('grant-serial',0x50,'mov ',dest=',%rcx')
    t.win('ticket-serial',0xf0,'cmp %rcx,')
    t.win('issued',0x110,'cmpl $0x9,')
    t.win('index',0x100,'cmp ',dest=',%dx')
    t.win('inventory',0xf8,'cmp %rcx,')
    exact = t.win('remaining',0x114,'cmp %esi,')
    t.win('grant-remainder',0x44,'mov ',exact-1,exact,dest=',%esi')
    t.seq('ticket-echo',exact+1,'jne ','lea 0xda(%r13),%rdx','xor %eax,%eax',
          'lea -0xaa(%rdx),%rcx','lea 0x16(%rdx),%rsi','lea -0x8a(%rdx),%rdi',
          'mov (%rcx,%rax,1),%r9w','cmp %r9w,(%rdx,%rax,1)','jne ',
          'mov (%rdi,%rax,4),%r10','cmp %r10,(%rsi,%rax,4)','jne ',
          'add $0x2,%rax','cmp $0xe,%rax')
    t.jump('seven-slots',exact+15,'jne',exact+7)
    t.win('grant-scan',0xb0,'lea ',dest=',%rsi')
    counts = t.call('memcmp')
    t.seq('scan',counts-2,'mov $0x38,%edx','lea 0xa0(%rsi),%rdi')
    t.seq('scan-guard',counts+1,'mov %eax,%edx','xor %eax,%eax','test %edx,%edx','jne ',
          'mov $0x1,%edi')
    held = t.call(ANON+'ticketControl')
    require(held==counts+6 and lock<checked<valid<held,'attestation order')
    t.dominates(held)
    for i in (checked+2,valid+2,exact+1,exact+9,exact+12,counts+4):
        t.rejects(i,held)
    t.call('mutex_unlock',held)
    sites = t.result()
    t = Trace(m,matches)
    t.one('pages','cmpl $0x7,0x58(%rbx)')
    t.call('n150_copy::GgttDiscovery::consistentGrant')
    scan = t.call('memcmp')
    t.seq('scan-compare',scan-3,'lea 0x88(%r13),%rsi','mov $0x38,%edx','xor %r12d,%r12d')
    t.seq('scan-refusal',scan+1,'test %eax,%eax','jne ')
    proof = t.one('remaining','mov 0x1c(%r13),%eax')
    t.seq('receipt',proof+1,'lea -0x1(%rax),%edx','cmp $0x61a7f,%edx','ja ',
          'cmp 0x20(%r13),%rax','jae ','cmpl $0x1,0x1c8(%rbx)','jne ',
          'cmpl $0x7,0x1cc(%rbx)','jne ','cmp 0x1d0(%rbx),%r15d','jne ',
          'cmp %r14d,0x1d4(%rbx)','sete %r12b','cmp %r14d,%r15d','setb %al',
          'and %eax,%r12d','cmp $0x1ff,%r14d','setbe %al','and %eax,%r12d')
    t.dominates(proof+19)
    for i in (scan+2,proof+3,proof+5,proof+7,proof+9,proof+11):
        t.rejects(i,proof+19)
    print('GGTT_V4_CLOCK=PASS ticket=160 remainder=44 originals=48 scan=104 offer=192'
          ' remainder=28 deadline=32 originals=80 scan=136 grant_receipt=456 static_only')
    return sites+t.result()


def translation_slots(p):
    t = Trace(p, ANON+'translation')
    for slot, cb in enumerate(('grant','parked','reserved','park','unpark','record','failure',
                               'dmaState','cleanup','cachePolicy','workStatus','enter','leave','confirm'),1):
        fn = p.function(ANON+cb)
        init = t.find(cb+'-address',lambda r:r.startswith('lea ') and f',%rax # {fn:x} <{ANON}{cb}(' in r)
        t.seq(cb+'-store', init+1, f'mov %rax,0x{slot*8:x}(%rdi)')
    t.dominates(init+1)
    return t.result()


# Live #103, x86-64. GCC inlines exactGrant and pageMatches separately in the
# kernel. The provider and DMA constructor use a mixture of SSE and scalar
# copies. Index operands below refer to instruction numbers within one symbol.
class Live(Trace):
    def at(self, label, start, pattern):
        """Compare fixed sequences, resolving branch labels and RIP references."""
        for n, wanted in enumerate(pattern.split('|')):
            i = start+n
            require(i < len(self.r), self.name+' truncated '+label)
            got = self.r[i]
            if re.fullmatch(r'j\w+ \d+', wanted):
                op, target = wanted.split()
                self.jump(f'{label}.{n}',i,op,int(target))
                continue
            if '(%rip)' in got:
                m = re.fullmatch(r'(.*?)-?0x[0-9a-f]+\(%rip\)(,?%?\w*) # ([0-9a-f]+) <(.+)>', got)
                require(m, self.name+' unrecognized RIP reference '+got)
                ref = m[4]
                name, _, off = ref.partition('+0x')
                address = self.obj.symbol(name)[0] + (int(off,16) if off else 0)
                require(address == int(m[3],16), self.name+' wrong RIP target')
                got = m[1]+ref.removeprefix(ANON).removeprefix(NS)+m[2]
            require(got==wanted, f'{self.name} {label}[{i}] expected {wanted!r}, got {got!r}')
            self.add(f'{label}.{n}', i)

    def transfer(self, label, at, name):
        self.call(name,at,at+1,label)
        target = self.r[at].split()[1]
        if '@plt>' not in self.r[at] and self.obj.match(name):
            resolved = self.obj.sym.get(name) or self.obj.match(name)
            require(len(resolved)==1 and int(target,16)==resolved[0][0], self.name+' wrong call target '+label)

    def guards(self, finish, guards, start=0):
        self.dominates(finish,guards,start)
        for i in guards:
            if self.r[i].startswith('j') and not self.r[i].startswith('jmp'):
                self.rejects(i,finish)

    def literal(self, label, i, value, reg):
        require((i,reg) in self.obj.refs(self.r,value),self.name+' literal '+label)
        self.add(label,i)


def live_provider(m):
    t = Live(m,MMIO+'ioInvalidate')
    t.at('entry',24,'mov 0x28(%rdi),%rax|test %rax,%rax|je 12|cmpq $0x0,0x30(%rdi)|je 12')
    t.at('guarded',32,'call *%rax|test %al,%al|je 12')
    t.transfer('initial-live',36,MMIO+'live')
    t.at('retiring',37,'test %al,%al|je 64|cmpb $0x0,0x3bb(%rbx)|je 72')
    for label,idx,arg,tag,op in (('cleared',41,2,b'pte_restore\0','je 64'),
                                  ('installed',72,1,b'pte_owner\0','jne 47')):
        t.at(label,idx,f'mov $0x{arg:x},%edx')
        t.literal(label+'-phase',idx+1,tag,'rsi')
        t.at(label+'-this',idx+2,'mov %rbx,%rdi')
        t.transfer(label+'-shadow',idx+3,MMIO+'shadowIntact')
        t.at(label+'-result',idx+4,'test %al,%al|'+op)
        t.dominates(55,range(idx,idx+6),idx)
        t.rejects(idx+5,55,idx==41)
    t.at('installed-reject',78,'jmp 64')
    t.at('neighbours',47,'mov 0x380(%rbx),%rax|test %rax,%rax|je 80|cmpq $0x0,0x28(%rax)|je 80|'
         'lock orq $0x0,(%rsp)|mov 0x380(%rbx),%rax|mov 0x270(%rbx),%rdi|call *0x28(%rax)|test %al,%al|jne 84')
    t.at('fault-select',58,'cmpb $0x0,0x3bb(%rbx)')
    t.literal('fault-owner',59,b'pte_owner\0','rax')
    t.literal('fault-restore',60,b'pte_restore\0','rdx')
    t.at('latch',61,'cmovne %rdx,%rax|mov %rax,0x360(%rbx)')
    t.at('guard-exit',64,'xor %r12d,%r12d|mov 0x270(%rbx),%rsi|mov 0x10(%rbx),%rdi|'
         'mov %r13d,%edx|call *0x30(%rbx)|and %r12d,%eax')
    t.at('fallback-only',80,'movl $0x1,0x8(%r12)|mov 0x8(%r12),%eax|cmp $0xffffffff,%eax|je 64')
    t.transfer('last-live',85,MMIO+'live')
    t.at('release',86,'mov %eax,%r12d|jmp 65')
    t.guards(55,(32,34,36,38,39,47,49,50,51,52,53,54))
    require(55 not in t.reach(0,{44,75}), 'neighbour check bypasses both shadow checks')
    require(80 not in t.reach(55) and 85 not in t.reach(58), 'fallback on failure')
    t.dominates(68,(62,64),58)
    print('LIVE_INVALIDATE=installed+cleared shadow checks, fence, neighbours+40, fault latch, isolated fallback')
    return t.result()


def live_platform(m,p):
    t = Live(m,ANON+'qualified')
    t.add('contract',unique(m.lookups(t.r,CONTRACT,'get_module'),'platform lookup'))
    require(t.proof['contract']==32,'contract lookup moved')
    t.at('lookup',29,'lea -0x118(%rbp),%rsi|movq $0x0,-0x118(%rbp)|mov %r14,%rdi')
    t.at('status',34,'test %eax,%eax|jne 191|mov -0x118(%rbp),%rdx|test %rdx,%rdx|je 249')
    t.at('handoff-storage',45,'lea -0xb0(%rbp),%r8')
    t.at('translation-slot',54,'mov 0x38(%rdx),%r11')
    t.at('translation-guard',67,'test %r11,%r11|je 203')
    t.at('request',76,'call *%rcx')
    t.transfer('profile',84,'n150_copy::valid46d4')
    t.at('translation',85,'mov -0x118(%rbp),%rcx|mov -0x128(%rbp),%r8|test %al,%al|je 238|'
         'mov %r8,%rdi|call *0x38(%rcx)|mov %eax,%r12d|test %eax,%eax|jne 246|'
         'mov -0xb0(%rbp),%rax|mov -0x118(%rbp),%rcx|test %rax,%rax|je 231')
    for i in range(1,15):
        t.at('handoff-slot'+str(i),96+i*2,f'cmpq $0x0,-0x{0xb0-8*i:x}(%rbp)|je 231')
    t.at('contract-save',128,'mov %rcx,sContract')
    for i,(src,dst,reg) in enumerate(((136,148,6),(138,156,7),(143,157,2),(144,158,3),
                                       (140,159,4),(146,160,5),(149,161,6))):
        t.at('read-handoff'+str(i),src,f'movdqa -0x{0xb0-i*16:x}(%rbp),%xmm{reg}')
        t.at('write-handoff'+str(i),dst,f'movups %xmm{reg},0x{0x20+i*16:x}(%rbx)')
    t.at('read-confirm',141,'mov -0x40(%rbp),%rcx')
    t.at('write-confirm',162,'mov %rcx,0x90(%rbx)')
    t.guards(162,list(t.proof.values()))
    sites = t.result() + translation_slots(p)
    t = Live(m,'n150_copy::NativeTranslatedDma::NativeTranslatedDma')
    t.at('last-slot-read',10,'mov 0x80(%rbp),%rax')
    t.at('last-slot-write',17,'mov %rax,0xa8(%rbx)')
    for i,(src,dst) in enumerate(((15,22),(20,52),(21,53),(24,54),(25,55),(29,56),(31,57))):
        t.at('source'+str(i),src,f'movdqu 0x{0x10+16*i:x}(%rbp),%xmm{i+1}')
        t.at('dest'+str(i),dst,f'movups %xmm{i+1},0x{0x38+16*i:x}(%rbx)')
    t.dominates(57)
    sites += t.result()
    name = 'n150_copy::NativeTranslatedDma::parkForCachePolicy'
    tail = m.dis(name)[118]
    require(tail.startswith('jmp '), 'leave tail')
    t = Live(m,name,(tail,))
    t.transfer('leave-tail',118,'n150_copy::NativeTranslatedDma::leave')
    t.transfer('enter',56,'n150_copy::NativeTranslatedDma::enter')
    t.at('park-once',57,'test %al,%al|je 85|mov 0x4254(%rbx),%eax|movb $0x1,0x425c(%rbx)|'
         'mov %r12,%rsi|mov 0x38(%rbx),%rdi|neg %eax|sbb %edx,%edx|xor %ecx,%ecx|and $0x3,%edx|'
         'call *0x58(%rbx)|test %al,%al|je 81|mov 0x38(%rbx),%rdi|mov %r12,%rsi|call *0x48(%rbx)|'
         'test %al,%al|je 81|movb $0x1,0x425d(%rbx)')
    t.guards(75,range(56,75))
    sites += t.result()
    t = Live(p,ANON+'park')
    t.at('epoch',7,'mov %rsi,%r13')
    t.at('return-arg',9,'mov %rcx,%r12')
    t.at('purpose',11,'mov %edx,%ebx')
    t.at('engines',177,'mov -0x44(%rbp),%eax|mov %r12,%r9|lea sStatus,%r8|mov %r13,%rdx|'
         'lea raw(unsigned long),%rcx|lea sScan,%rsi|lea sEngines,%rdi|mov %eax,sParkStage')
    t.transfer('begin',185,'n150_copy::NativeEnginePark::begin')
    t.at('parked',186,'mov %al,sParked|mov %eax,%r12d|test %al,%al|je 265|lea sReference,%rax|'
         'cmp %rax,sCycle|jne 29|or sRecovery,%ebx|jne 29|cmpl $0x0,sWork|je 29|mov %r13,%rdi')
    t.transfer('admissible',198,ANON+'admissible')
    t.at('all-engines',199,'test %al,%al|je 29|mov $0x1,%esi|lea sEngines,%rdi')
    t.transfer('held',203,'n150_copy::NativeEnginePark::held')
    t.at('held-guard',204,'test %al,%al|je 29')
    t.at('takeover',221,'mov 0x40(%rax),%rbx|test %rbx,%rbx|je 29|mov sScan+0x40,%rsi|'
         'mov sScan+0x48,%rdi|mov sScan+0x28,%rdx|mov sScan+0x20,%rax|movzwl sScan+0x402,%r10d|'
         'push %rdi|mov %r13,%rdi|push %rsi|push %rdx|mov %r10d,%edx|push %rax|'
         'mov sStatus+0x1c,%r9d|mov sScan+0x10,%rcx|mov sScan+0x18,%r8|mov sScan,%rsi|call *%rbx')
    t.guards(239,list(t.proof.values()))
    t.at('choose-restore',15,'cmp $0x2,%ebx|je 50|cmp $0x3,%ebx|je 41|mov $0x10,%eax|test %r12,%r12|je 68')
    t.at('restore-token',50,'test %r12,%r12|je 57|mov %r13,%rsi|mov %r12,%rdi')
    t.transfer('validate',54,'n150_copy::BcsReturn::valid')
    t.at('restore-guards',55,'test %al,%al|je 65|mov sRecovery,%ecx|test %ecx,%ecx|je 65|'
         'cmpl $0x2,sStatusV2+0x58|jne 65|movl $0x11,-0x44(%rbp)|jmp 75')
    t.at('cache-restore',47,'movl $0x12,-0x44(%rbp)|jmp 75')
    t.at('initial',72,'movl $0x10,-0x44(%rbp)')
    t.at('failure-stage',265,'cmpl $0x0,sStatusV2+0x4c|jne 28|mov -0x44(%rbp),%eax|jmp 25')
    t.at('latch',25,'mov %eax,sStatusV2+0x48|movabs $0x8000000f00000037,%rax|mov %rax,sStatusV2+0x4c')
    t.guards(185,range(52,64),52)
    t.guards(27,(265,266,267,268),265)
    print('PLATFORM_V5_CHAIN=qualified translation+56 handoff=120 park+32 purpose+return, first failure, engine begin held takeover+64')
    return sites + t.result() + live_finish(p)


def live_finish(p):
    # The release compiler inlined both held(true) tests inside finish().
    # Retain exact loop bounds, per-engine bit test, STOP argument, safety
    # callbacks and separate failure exits before releasing a single STOP.
    park='n150_copy::NativeEnginePark::'
    t=Live(p,park+'finish')
    t.at('lost',0,'cmpb $0x0,0x14d(%rdi)|jne 185')
    t.at('armed',9,'cmpb $0x0,0x14c(%rdi)|jne 77')
    t.at('stop-args',22,'xor %edx,%edx|mov %r12d,%esi|mov %rbx,%rdi')
    t.transfer('stop',25,park+'stop')
    t.at('stop-failure',26,'test %al,%al|jne 17|movb $0x1,0x14d(%rbx)')
    for n,start,end,failure in (('pre',77,130,29),('post',165,189,28)):
        t.transfer(n+'-safe',start,park+'safe')
        t.at(n+'-mask',start+1,f'test %al,%al|je {failure}|mov 0x140(%rbx),%r13d|xor %r12d,%r12d|jmp {start+10}')
        t.at(n+'-loop',start+7,f'add $0x1,%r12d|cmp $0x5,%r12d|je {end}|bt %r12d,%r13d|'
             f'jae {start+7}|mov $0x1,%edx|mov %r12d,%esi|mov %rbx,%rdi')
        t.transfer(n+'-idle',start+15,park+'quiescent')
        t.at(n+'-check',start+16,f'test %al,%al|jne {start+7}|jmp {failure}')
        t.at(n+'-own',end,'mov %rbx,%rdi')
        t.transfer(n+'-safe-end',end+1,park+'safe')
        t.at(n+'-checked',end+2,f'test %al,%al|je {failure}')
        t.guards(25,(start,start+1,start+2,start+3,start+4,start+5,end,end+1,end+2,end+3),start)
        t.dominates(start+15,range(start+10,start+15),start)
        require(25 not in t.reach(start+18),n+' failed held reached STOP release')
    t.at('mode',140,'mov 0x184(%rbx),%ecx|test %ecx,%ecx|jne 187|testb $0x1,0x17c(%rbx)|jne 28|'
         'mov $0x80000,%edx|mov $0x2229c,%esi|mov %rbx,%rdi')
    t.transfer('mode-restore',148,park+'write')
    t.at('mode-failure',149,'test %al,%al|je 28|mov $0x2229c,%esi|mov %rbx,%rdi')
    t.transfer('mode-posted',153,park+'read')
    t.at('mode-guard',154,'cmp $0xffffffff,%eax|je 28|mov $0x2229c,%esi|mov %rbx,%rdi')
    t.transfer('mode-read',158,park+'read')
    t.at('mode-final',159,'test $0x8,%al|jne 28|cmpb $0x0,0x14c(%rbx)|movb $0x1,0x190(%rbx)|je 28')
    t.at('old-stop',193,'mov 0x188(%rbx),%edx|mov 0x148(%rbx),%eax|test %edx,%edx|je 12|'
         'and $0xfffffffe,%eax|mov %eax,0x148(%rbx)|jmp 12')
    t.guards(148,(143,144,145,146,147),143)
    t.guards(25,range(149,164),148)
    print('TL10_FINISH_INLINE=2 held loops, STOP + IDLE, mode, old STOP, refusal')
    return t.result()


def live_takeover(k):
    t = Live(k,NS+'takeoverGgtt')
    state = k.symbol(NS+'state')[0]-2**64
    t.at('epoch',7,'mov %rdi,%rbx')
    t.at('ranges',9,'mov 0x10(%rbp),%r12|mov 0x18(%rbp),%r13|movb $0x0,-0x31(%rbp)|'
          'mov 0x20(%rbp),%rdi|mov 0x28(%rbp),%r10')
    t.at('lock',60,'movzbl -0x31(%rbp),%eax|test %al,%al|je 41|mov state+0x50,%r11')
    t.at('live',67,'mov state+0x11b0,%rax|test %r11,%r11|je 38|mov %rax,%r14|shr $0x20,%r14|'
          'cmp %r14,%r11|jne 38|test $0x4,%al|je 38|test $0x10,%al|jne 38|and $0x88,%eax|'
          'cmp $0x80,%rax|jne 38')
    t.at('custody',81,'cmpb $0x0,state+0xb9|je 38|movzbl state+0xb8,%eax|test %al,%al|je 38|'
          'cmpq $0x0,state+0x180|jne 38|cmpb $0x0,state+0xba|jne 38|mov state+0x58,%eax|'
          'or state+0x1198,%eax|jne 38')
    t.at('engines',93,'mov %r9d,%eax|not %eax|test $0x7,%al|jne 38|cmp $0x1f,%r9d|ja 38')
    t.at('ggc',99,'cmp $0xfffe,%edx|ja 38|not %edx|and $0xc0,%edx|jne 38')
    t.at('bar0',104,'mov state,%rax|sub $0x800000,%rax|cmp %rsi,%rax|jne 38|movzbl state+0x98,%eax|'
          'test %al,%al|je 38')
    t.at('bar2',111,'mov state+0x1938,%rdx|cmp %rcx,%rdx|jne 38|mov state+0x1940,%r9|'
          'cmp %r8,%r9|jne 38|cmp $0x7ffffff,%r9|jbe 38')
    t.at('active',119,'mov state+0x11a0,%rax|sub %rcx,%rax|cmp %rdi,%rax|jne 38|'
          'cmp %r10,state+0x11a8|setne %al|test %r12,%r12|sete %cl|or %cl,%al|jne 38')
    t.at('stolen',129,'lea -0x1(%r13),%rax|cmp $0x1fffffff,%rax|ja 38|mov %rdx,%rcx|'
          'lea -0x1(%r9),%rax|or %r9,%rcx|and %rcx,%rax|mov %r13,%rcx|or %r12,%rcx|'
          'and $0xfff,%ecx|or %rcx,%rax|jne 38|mov $0x1,%ecx|shl $0x27,%rcx|sub %r13,%rcx|'
          'cmp %r12,%rcx|jb 38')
    t.at('no-alias',146,'lea 0x0(%r13,%r12,1),%rcx|cmp %rcx,%rsi|jae 152|add $0x1000000,%rsi|'
          'cmp %rsi,%r12|jb 38|cmp %rcx,%rdx|jae 157|add %r9,%rdx|cmp %rdx,%r12|jb 38')
    t.at('inventory',157,'movzbl state+0x1949,%edx|test %dl,%dl|jne 38|mov state+0x1590,%ecx|'
          'shl $0x4,%rcx|jmp 175')
    t.at('backing',163,f'mov {state+0x1598:#x}(%rax),%rdx|cmp %r12,%rdx|jb 38|'
          f'mov {state+0x15a0:#x}(%rax),%rsi|cmp %rsi,%r13|jb 38|mov %r13,%r8|sub %r12,%rdx|'
          'add $0x10,%rax|sub %rsi,%r8|cmp %rdx,%r8|jb 38|cmp %rcx,%rax|jne 163')
    t.at('owned',177,'mov state+0xa8,%r14|sub state,%r14|shl $0x9,%r14|mov state+0xb0,%r15|'
          'cmp $0xffffff,%r14|jbe 38|mov state+0xa0,%rax|shl $0x9,%r15|add %rdi,%rax|'
          'add $0x200000,%rax|cmp %rax,%r14|jb 38|test %r15,%r15|je 38|'
          'lea 0x200000(%r14,%r15,1),%rax|cmp %rax,state+0x1940|jb 38')
    t.transfer('final-live',195,NS+'GgttLock::working')
    t.at('commit',196,'test %al,%al|je 38|mov %r14,state+0x170|mov %r15,state+0x178|'
          'mov %r12,state+0x160|mov %r13,state+0x168|mov state+0x50,%rdx|mov %rdx,state+0x180|'
          'mov %rbx,state+0x188')
    # The second half of an interval test can be skipped when disjoint.
    optional = set(range(149,152)) | set(range(154,157)) | set(range(163,175))
    t.dominates(204,set(t.proof.values())-optional)
    for i in t.proof.values():
        if t.r[i].startswith(('je ','jne ','ja ','jb ','jbe ')) and i!=176:
            t.rejects(i,198)
    t.at('lease',207,'test $0x110,%eax|jne 30|mov %rax,%r11|or $0x100,%r11|lock cmpxchg %r11,state+0x11b0|'
          'jne 30|cmp state+0x11d0,%rbx|movb $0x1,-0x31(%rbp)|je 30|'
          'lock andq $0xfffffffffffffeff,state+0x11b0|movb $0x0,-0x31(%rbp)')
    print('KERNEL_TAKEOVER=lease engines GGC BAR0 BAR2 active stolen backing guards epoch token')
    return t.result()


def live_issued_clock(k):
    t = Live(k,ALLOC)
    base = k.symbol(NS+'state')[0]
    t.at('ticket',5,'mov %rdi,%r8|mov $0x14,%ecx|mov %rdx,%rdi')
    t.at('deadline-arg',12,'mov %rsi,%r12')
    t.at('ticket-arg',14,'mov %rdx,%rbx')
    t.at('ticket-zero',17,'rep stos %rax,%es:(%rdi)|movl $0x1,0x28(%rdx)')
    t.at('once',88,'movzbl state+0x98,%eax|test %al,%al|je 54|cmpq $0x0,state+0xa0|je 54|'
          'cmpb $0x0,state+0xba|jne 54|mov state+0x58,%eax|or state+0x1198,%eax|jne 54|'
          'movb $0x1,state+0xba|mov %r8,(%rbx)|movl $0x2,0x28(%rbx)|cmpb $0x0,state+0xb9|je 54')
    t.at('ownership',104,'cmp %r8,state+0x188|jne 54|mov state+0x180,%rax|test %rax,%rax|je 54|'
          'mov state+0x50,%rdx|cmp %rdx,%rax|jne 54|movl $0x7,0x28(%rbx)')
    t.transfer('initial',113,'system_time')
    t.at('initial-range',114,'mov %rax,-0x30(%rbp)|cmp %r12,%rax|jae 54|test %rax,%rax|je 54|'
          'mov %r12,%rdx|sub %rax,%rdx|cmp $0x61a80,%rdx|ja 54|test %r12,%r12|js 54')
    t.at('inventory',125,'mov state+0xa8,%rax|mov %rax,state+0x10|movabs $0x100000001,%rax|'
          'mov %rax,state+0x5c|xor %eax,%eax|movl $0x1,state+0x58')
    t.transfer('read-only-map',141,NS+'mapGgttPage')
    t.at('mapped',146,'test %eax,%eax|js 54')
    t.transfer('close',158,'delete_area')
    t.at('closed',159,'movq $0x0,state+0x90|test %eax,%eax|jne 191|mov state+0x68,%eax|test %eax,%eax|jne 191')
    t.transfer('final',165,'system_time')
    t.at('sample',167,'mov %rax,%r13')
    t.transfer('still-held',168,NS+'GgttLock::working')
    t.at('budget',169,'test %al,%al|je 192|cmp -0x30(%rbp),%r13|jb 175|cmp %r12,%r13|jb 206')
    t.at('residue',206,'cmpl $0x9,0x28(%rbx)|jne 54|sub %r13d,%r12d|mov $0x28,%ecx|mov %rbx,%rsi|'
          'mov %r12d,0x2c(%rbx)|mov state+0x50,%rdx|shl $0x20,%rdx|or $0x1,%rdx|mov %rdx,0x8(%rbx)|'
          f'mov $0x{base+0xc0:x},%rdx|mov %rdx,%rdi|{COPY}|movl $0x1,state+0x1198')
    t.at('page',220,'movzwl 0x18(%rbx),%edx|orl $0x2,state+0x5c|shl $0xc,%rdx|add state,%rdx|'
          'mov %rdx,state+0x18|movl $0x2,state+0x58')
    t.guards(225,set(t.proof.values())-{174})
    t.dominates(225,[174])
    t.rejects(174,218,False)
    t.at('late',175,'movl $0x7,0x28(%rbx)|jmp 54')
    t.at('lost',191,'lock orq $0x18,state+0x11b0|movl $0x8,0x28(%rbx)|jmp 54')
    t.at('scan-args',194,'mov state+0x68,%eax|lea 0x1(%r14),%edx|cmp %eax,%edx|jne 153|'
          'mov -0x28(%rbp),%rsi|mov %rbx,%r8|mov %r12,%rcx|lea -0x30(%rbp),%rdx|lea -0x31(%rbp),%rdi')
    t.transfer('scan',203,NS+'firstFit')
    t.at('scan-status',204,'mov %eax,0x28(%rbx)|jmp 153')
    t.dominates(158,(204,205),203)
    sites = t.result()
    t = Live(k,NS+'firstFit')
    baseline = base + 0x190 - 2**64
    t.at('double-read',72,'mov (%rdx),%rax|mov (%rdx),%rdx|addl $0x1,0x10(%rbx)|cmp $0x1ff,%r12|'
          'je 166|cmp $0xffffffffffffffff,%rax|je 283|cmp $0xffffffffffffffff,%rdx|je 283|'
          f'cmp %rdx,%rax|jne 287|mov %rax,{baseline:#x}(,%r12,8)')
    t.at('filters',101,'cmp $0x1ff,%r12|je 169|test $0x3,%al|jne 159|mov state+0x160,%rcx|'
          'mov state+0x168,%r8|movabs $0x7ffffff000,%rdx|and %rax,%rdx|add %rcx,%r8|'
          'cmp %r8,%rdx|jae 115|add $0x1000,%rdx|cmp %rdx,%rcx|jb 159')
    t.at('eligible',121,'addl $0x1,0x14(%rbx)|add $0x1,%r13d|or %r8,-0x70(%rbp,%rdx,8)')
    t.at('context',128,'cmp $0x4,%r13d|jne 135|cmp $0x200,%edi|sete %dl|sub $0x3,%r15d|'
          'test %dl,%dl|cmovne %r15d,%edi')
    t.at('cadence',138,'test $0x1f,%r12b|jne 70')
    t.at('minimum',169,'cmp $0x200,%edi|je 296|cmp $0x6,%esi|jbe 294|mov %edi,%eax|mov %di,0x20(%rbx)')
    for i,j in enumerate((181,184,187),1):
        t.at('contiguous-'+str(i),j,f'mov %ax,0x{0x20+2*i:x}(%rbx)')
    t.at('auxiliary',204,'mov %ax,0x1a(%rbx,%rdx,2)|add $0x1,%eax|cmp $0x1fe,%eax|jbe 191|'
          'cmp $0x3,%ecx|jne 148')
    t.at('originals',214,'mov %ax,0x18(%rbx)|xor %eax,%eax|movzwl 0x1a(%rbx,%rax,1),%edx|'
          f'mov %rdx,%rcx|mov {baseline:#x}(,%rdx,8),%rdx|mov %rdx,0x30(%rbx,%rax,4)|'
          'test %rdx,%rdx|je 223|addl $0x1,0x8c(%rbx)|add %esi,%ecx|mov %ecx,%ecx|'
          'lea 0x0(%r13,%rcx,8),%rcx|mov (%rcx),%rcx|cmp %rcx,%rdx|jne 148|add $0x2,%rax|'
          'cmp $0xe,%rax|jne 216|mov $0x9,%eax')
    t.at('inventory-live',262,'mov state+0x68,%eax|test %eax,%eax|je 148')
    t.transfer('sample',265,'system_time')
    t.at('scan-clock',266,'mov -0x80(%rbp),%r11|cmp (%r11),%rax|jb 290|mov -0x78(%rbp),%rsi|'
          'cmp %rsi,%rax|jae 290')
    t.at('advance',274,'mov %rax,(%r11)')
    t.at('budget',290,'mov $0x7,%eax|jmp 20')
    t.dominates(232,(72,73,81,82,83,101,102,169,170,171,172,174,181,184,187,209,216,218,219,228,231))
    t.rejects(268,232)
    t.rejects(271,232)
    return sites + t.result()


def live_exact(k,fn,start,fail,reg,dword,word,wide):
    t = Live(k,NS+fn)
    base = k.symbol(NS+'state')[0]
    slots = base+0xda-2**64
    originals = base+0xf0-2**64
    t.at('serial-epoch',start,f'mov 0x8({reg}),%rax|test %rax,%rax|je {fail}|cmpl $0x9,0x28({reg})|'
         f'jne {fail}|mov state+0xc0,{wide}|cmp {wide},({reg})|jne {fail}')
    t.at('residue',start+8,f'mov 0x2c({reg}),%edx|test %edx,%edx|je {fail}|cmp state+0xec,%edx|'
         f'jne {fail}|cmp state+0xc8,%rax|jne {fail}|movzwl state+0xd8,%eax|cmp %ax,0x18({reg})|jne {fail}')
    t.at('counts',start+18,f'mov state+0x68,%eax|test %eax,%eax|jne {fail}|mov state+0xd0,%rax|'
         f'cmp %rax,0x10({reg})|jne {fail}|mov ({reg}),%rax|cmp %rax,state+0x188|jne {fail}')
    t.at('owner',start+27,f'mov state+0x180,%rdx|mov state+0x50,%rax|cmp %rax,%rdx|jne {fail}|'
         f'mov state+0x180,%rax|shl $0x20,%rax|or $0x1,%rax|cmp %rax,0x8({reg})|jne {fail}')
    t.at('scan-args',start+36,f'lea 0x68({reg}),%rdi|mov $0x38,%edx|mov $0x{base+0x128:x},%rsi')
    t.transfer('scan-compare',start+39,'memcmp')
    t.at('seven-words',start+40,f'test %eax,%eax|jne {fail}|xor %eax,%eax|movzwl {slots:#x}(%rax),{dword}|'
         f'cmp {word},0x1a({reg},%rax,1)|jne {fail}|mov {originals:#x}(,%rax,4),{wide}|'
         f'cmp {wide},0x30({reg},%rax,4)|jne {fail}|add $0x2,%rax|cmp $0xe,%rax|jne {start+43}')
    t.guards(start+52,range(start,start+51),start)
    t.dominates(start+52,(start+51,),start)
    return t


def live_ticket_proof(k):
    base = k.symbol(NS+'state')[0]-2**64
    baseline = base + 0x190
    t = live_exact(k,'mapTicket',100,52,'%r12','%esi','%si','%rsi')
    t.at('ticket-dispatch',98,'test %r12,%r12|je 46')
    t.at('public-map',46,'cmpb $0x0,state+0xba|jne 52|movzbl state+0xb8,%eax|test %al,%al|je 159')
    t.at('reserved',152,'cmpl $0x1,state+0x1198|jne 52|cmpl $0x1,state+0x60|jne 52|'
         'movzwl 0x18(%r12),%esi|shl $0xc,%rsi|add state,%rsi')
    t.at('area-check',162,f'mov %eax,%edx|add $0x1a,%rdx|mov {base:#x}(,%rdx,4),%edx|test %edx,%edx|'
         'jne 52|add $0x1,%eax|mov state+0x58,%edx|cmp %edx,%eax|jb 162')
    t.at('consume',177,f'cmp %rsi,{base+0x10:#x}(,%rax,8)|jne 214|mov %r8d,%edx|shl %cl,%edx|mov %edx,%edi|'
         'and state+0x5c,%edi|je 214|mov state+0x60,%edi|test %edx,%edi|jne 214|or %edx,%edi')
    t.at('once',189,'mov %edi,state+0x60')
    t.transfer('writable-map',197,NS+'mapGgttPage')
    t.at('save',200,'test %eax,%eax|js 220|test %r12,%r12|je 53|mov (%rbx),%rdx|test %rdx,%rdx|'
         'je 53|test $0x7,%dl|jne 53|mov %rdx,state+0x1190')
    t.dominates(197,(151,152,153,154,155,156,157,158,168,177,182,185,187,189),100)
    t.dominates(209,(197,201,203,206,208))
    sites = t.result()
    t = live_exact(k,'controlGgtt',83,246,'%rbx','%edx','%dx','%rdx')
    t.at('selectors',135,'cmp $0x2,%r12d|je 262|mov state+0x6c,%eax|test %eax,%eax|je 246|'
         'cmp $0x3,%r12d|je 215|cmp $0x1,%r12d|je 293|test %r12d,%r12d|jne 246|'
         'cmpl $0x1,state+0x1198|jne 246')
    t.at('strict',177,'cmpq $0x0,state+0x1190|je 246|mov state+0x6c,%eax|test %eax,%eax|je 246|'
         f'mov state+0x1190,%rax|lea (%rax,%rdx,1),%rcx|mov (%rcx),%rcx|cmp {baseline:#x}(%rdx),%rcx|'
         'jne 246|add $0x8,%rdx|cmp $0x1000,%rdx|jne 183')
    t.transfer('recheck',191,NS+'GgttLock::working')
    t.at('claimed',192,'test %al,%al|je 246|movl $0x2,state+0x1198')
    t.at('neighbours',215,'cmpl $0x2,state+0x1198|jne 246')
    t.at('page',226,'cmpq $0x0,state+0x1190|je 246|mov state+0x6c,%eax|xor %edx,%edx|'
         'mov state+0x1190,%rsi|test %eax,%eax|je 246')
    t.at('baseline',234,f'mov (%rsi),%rax|cmp {baseline:#x}(,%rdx,8),%rax|je 282|xor %eax,%eax')
    t.at('seven-exceptions',239,f'movzwl {base+0xda:#x}(%rax,%rax,1),%ecx|cmp %edx,%ecx|je 282|'
         'add $0x1,%rax|cmp $0x7,%rax|jne 239')
    t.at('refusal',246,'xor %eax,%eax')
    t.at('return-guard',262,'mov state+0x6c,%eax|test %eax,%eax|jne 246')
    t.at('return',268,'mov state+0x11b0,%rax|test $0xfffff800,%eax|jne 246|mov state+0x1198,%eax|'
         'sub $0x1,%eax|cmp $0x1,%eax|ja 246|movl $0x3,state+0x1198')
    t.at('all-512',282,'add $0x1,%rdx|add $0x8,%rsi|cmp $0x200,%rdx|jne 234')
    t.at('hold',293,'cmpl $0x2,state+0x1198|movzbl -0x21(%rbp),%eax|jne 246')
    for target in (194,215,275,293):
        t.dominates(target,(83,134,135))
    t.dominates(194,(144,145,146,147,185,186,189,191,193))
    t.dominates(286,(141,215,216,226,229,234,235,236,282,284,285))
    require(286 not in t.reach(245) and 286 not in t.reach(237,{241}),
            'mismatched non-exception PTE accepted')
    sites += t.result()
    t = live_exact(k,'detachGgtt',49,152,'%rbx','%edi','%di','%rdi')
    t.at('detach',104,'mov state+0x11b0,%rax|and $0xfffff800,%eax|cmp $0x200000,%rax|jne 152|'
         'mov state+0x6c,%eax|lea 0x1(%r12),%edx|cmp %eax,%edx|jne 152|mov state+0x1198,%eax|'
         'lea -0x1(%rax),%edx|cmp $0x1,%edx|ja 152|cmp $0x2,%eax|je 161')
    t.transfer('close',124,'delete_area')
    t.at('clear',125,'movq $0x0,state+0x90|test %eax,%eax|jne 132|movq $0x0,state+0x1190|mov state+0x6c,%eax')
    t.at('restore',161,'cmpq $0x0,state+0x1190|je 152|mov state+0x6c,%eax|test %eax,%eax|je 152|'
         f'mov state+0x1190,%rcx|xor %eax,%eax|lea (%rcx,%rax,1),%rdx|mov (%rdx),%rdx|cmp {baseline:#x}(%rax),%rdx|'
         'jne 152|add $0x8,%rax|cmp $0x1000,%rax|jne 168|jmp 118')
    t.dominates(124,(49,100,107,111,115,117))
    t.dominates(124,range(161,176),161)
    t.rejects(171,124)
    print('KERNEL_TICKET_PROOF=map/control/detach inline exact grants x3, seven originals, neighbours and full-page restoration checks')
    return sites+t.result()


def live_vendor_clock(m):
    t = Live(m,OFFER)
    t.at('offer-argument',16,'mov %r9,-0x50(%rbp)')
    t.at('deadline',122,'mov -0x50(%rbp),%rcx|mov %rax,sWindows+0x188|lea sWindows+0xe8,%rdx|'
         'mov %rbx,%rdi|mov 0x20(%rcx),%rsi|mov %rsi,sWindows+0x48|call *0x20(%rax)')
    t.at('allocation',130,'mov %eax,%r8d|mov sWindows+0x110,%eax|cmp $0x9,%eax|ja 136')
    t.at('scan',136,'mov sWindows+0xf8,%rax|mov %rdx,sWindows+0x70|mov $0xe,%ecx|mov %rax,sWindows+0x68|'
         f'lea sWindows+0xb0,%rax|lea 0xa0(%rax),%rsi|mov %rax,%rdi|sub $0xb0,%rax|{COPY}')
    t.at('originals',145,'mov %rax,%rdx|lea 0x38(%rax),%rcx|mov 0x118(%rdx),%rsi|add $0x8,%rdx|'
         'mov %rsi,0x70(%rdx)|cmp %rdx,%rcx|jne 147')
    t.at('remaining',152,'mov sWindows+0xf0,%rdx|lea sWindows+0x28,%r10|mov -0x50(%rbp),%rdi|'
         'mov $0x30,%ecx|mov %r10,%rsi|mov %rdx,sWindows+0x50|mov sWindows+0x114,%edx|'
         f'mov %edx,sWindows+0x44|{COPY}')
    t.at('issued',161,'test %r8b,%r8b|je 25|cmpl $0x9,sWindows+0x110|jne 25|cmpq $0x0,sWindows+0xf0|'
         'je 25|cmp sWindows+0xe8,%rbx|jne 25|movw $0x1,sWindows+0x30|movzwl sWindows+0x100,%edx|'
         'mov %dx,sWindows+0x32')
    t.at('slots',172,'lea -0x1a(%r10),%rdx|movzwl 0x102(%rax),%ecx|add $0x2,%rax|mov %cx,0x56(%rax)|'
         'cmp %rdx,%rax|jne 173')
    t.at('final',178,f'mov -0x50(%rbp),%rdi|mov $0x30,%ecx|mov %r10,%rsi|mov -0x58(%rbp),%r8|{COPY}')
    t.transfer('valid',188,'n150_copy::validOffer')
    t.at('ggms',189,'test %al,%al|je 25|movzwl sWindows+0x32,%eax|lea 0x14(%r13),%ecx|'
         'mov $0x1,%edx|shl %cl,%edx|add $0x1,%eax|shl $0xc,%eax|cmp %eax,%edx|jb 25|'
         'mov sContract,%rax|mov %rbx,%rdi|call *0x28(%rax)')
    t.dominates(201)
    t.guards(201,(162,164,166,168,190,198))
    sites = t.result()
    t = Live(m,'n150_copy::validOffer')
    t.at('seven',102,'add $0x1,%r10|cmp $0x7,%r10|jne 189')
    t.at('budget',179,'mov 0x1c(%rdi),%r10d|lea -0x1(%r10),%r11d|cmp $0x61a7f,%r11d|ja 91|'
         'mov 0x20(%rdi),%r11|cmp %r11,%r10|jae 91|test %r11,%r11|js 91|xor %r10d,%r10d')
    t.at('originals',189,'mov 0x50(%rdi,%r10,8),%r11|mov %r10d,%r13d|and $0x3,%r11d|jne 91|'
         'movzwl 0x30(%rdi,%r10,2),%r12d|cmp $0x1fe,%r12w|ja 91|cmp $0x3,%r10|jbe 203|'
         'movzwl 0x36(%rdi),%r14d|movzwl %r12w,%ebx|lea -0x3(%r10,%r14,1),%r14d|cmp %r14d,%ebx|jne 91')
    t.at('unique',203,'cmp %r13d,%r11d|jae 102|add $0x1,%r11|cmp 0x2e(%rdi,%r11,2),%r12w|jne 203|jmp 91')
    t.guards(104,(182,185,187,192,195))
    return sites + t.result()


def live_mmio_clock(m):
    t = Live(m,CHOOSE)
    t.at('previous',67,'mov 0x378(%rbx),%rsi')
    t.at('save',71,'mov %rsi,-0x100(%rbp)')
    t.transfer('start',74,'system_time')
    t.at('initialize',75,'lea -0xf0(%rbp),%rdi|mov $0x30,%ecx|mov -0x100(%rbp),%rsi|mov %rax,%rdx|'
         'mov %rax,0x370(%rbx)|mov -0x120(%rbp),%r10|mov %rax,0x378(%rbx)|xor %eax,%eax|'
         'mov -0x110(%rbp),%r11|mov %rdi,-0x108(%rbp)|rep stos %eax,%es:(%rdi)')
    t.at('start-guards',86,'lea -0x1(%rdx),%rax|movabs $0x7ffffffffff9e57e,%rcx|cmp %rax,%rcx|'
         'setb %r8b|cmp %rsi,%rdx|setb %al|or %al,%r8b|je 100')
    t.at('timeline',100,'mov 0x3c0(%rbx),%rax|test %rax,%rax|je 106|cmp (%rax),%rdx|jb 94|mov %rdx,(%rax)')
    t.at('until',106,'mov 0x370(%rbx),%rax|add $0x61a80,%rax|cmpq $0x0,0x18(%rbp)|mov %rax,-0xd0(%rbp)|'
          'je 199|mov 0x18(%rbp),%rax|mov (%rax),%rax|test %rax,%rax|je 199|mov 0x18(%rbp),%rcx|'
          'cmpq $0x0,0x8(%rcx)|je 199|cmpq $0x0,0x10(%rcx)|je 199|cmpq $0x0,0x18(%rcx)|je 199')
    t.at('offer',132,'mov -0x108(%rbp),%r9|call *%rax')
    t.dominates(133,set(t.proof.values())-{103,104,105})
    t.at('allocation',136,'mov %eax,%r8d|mov -0xa8(%rbp),%rax')
    t.at('scan-if-present',140,'test %rax,%rax|je 156|mov -0xb0(%rbp),%rdx')
    t.at('scan-record',144,'mov %rax,0x150(%r12)|lea 0x160(%r12),%rdi|mov %rsi,0x20(%r12)|'
         f'mov $0xe,%ecx|lea -0x68(%rbp),%rsi|mov %rdx,0x158(%r12)|{COPY}')
    t.at('success',156,'test %r8b,%r8b|je 202|movzwl -0xe8(%rbp),%ecx|mov %cx,-0x100(%rbp)|test %cx,%cx|'
         'je 202|test %rax,%rax|je 175')
    t.at('echo',164,'mov 0x370(%rbx),%rax|lea 0x61a80(%rax),%rdx|cmp %rdx,-0xd0(%rbp)|jne 94|'
         'mov -0xd4(%rbp),%edx|lea -0x1(%rdx),%ecx|cmp $0x61a7f,%ecx|ja 94|sub %rdx,%rax|'
         'add $0x61a80,%rax|mov %rax,0x378(%rbx)')
    t.transfer('validated',186,'n150_copy::validOffer')
    t.at('valid',187,'cmpq $0x40,0x10(%rbp)|ja 191|sub $0x1,%al|je 215')
    for i,fail in ((255,94),(332,94),(449,94),(457,94),(498,98)):
        t.transfer('resample'+str(i),i,SAMPLE)
        t.at('on-clock'+str(i),i+1,f'test %al,%al|je {fail}')
    t.at('neighbour-slot',302,'cmpq $0x0,0x28(%rcx)|je 191')
    t.at('writable',305,'mov 0x18(%rbp),%rax|lea 0x258(%rbx),%r8|mov %r15,%rcx|mov -0x100(%rbp),%rsi|'
         'mov -0x110(%rbp),%rdi|mov $0x200000,%edx|call *0x8(%rax)|mov %eax,0x268(%rbx)|test %eax,%eax|js 539')
    t.at('claim',483,'call *0x10(%rax)|test %al,%al|jne 493')
    t.dominates(311,(67,74,87,90,93,100,107,109,157,161,163,186,188,190,255,257))
    t.dominates(255,range(164,175),164)
    require(164 in t.reach(133), 'no echo path after offer')
    t.dominates(483,(311,332,334,449,451,457,459))
    t.dominates(498,(483,485))
    for i in (104,157,161,167,171,188,257,334,451,459):
        t.rejects(i,311 if i<311 else 483)
    for i in (93,190):
        t.rejects(i,311,False)
    sites = t.result()
    t = Live(m,SAMPLE)
    t.transfer('time',5,'system_time')
    t.at('search',6,'test %rax,%rax|jle 27|cmp 0x378(%rbx),%rax|jb 27|mov %rax,%rdx|sub 0x370(%rbx),%rdx|'
          'cmp $0x61a7f,%rdx|ja 27|mov 0x3c0(%rbx),%rdx|test %rdx,%rdx|je 20|cmp (%rdx),%rax|'
          'jb 27|mov %rax,(%rdx)|mov $0x1,%edx|mov %rax,0x378(%rbx)')
    t.at('poison',27,'mov $0xffffffffffffffff,%rax|xor %edx,%edx|mov %rax,0x378(%rbx)')
    t.guards(21,(5,7,9,13))
    t.rejects(18,21)
    return sites+t.result()


def live_confirm_clock(m):
    t = Live(m,'n150_copy::confirmBootGrant')
    t.transfer('lock',12,'mutex_lock')
    t.at('claimed',38,'cmpb $0x0,sWindows+0x1d0|je 18|cmpl $0x1,sWindows+0x24|jne 18')
    t.at('grant',43,'lea sWindows+0x28,%r15|mov %r14,%rdi|mov %r15,%rsi|shr $0x15,%rdx')
    t.transfer('diagnostic',47,'n150_copy::PrepareDiagnostic::matchesGrant')
    t.at('diagnostic-valid',48,'test %al,%al|je 18')
    t.transfer('validated',56,'n150_copy::validOffer')
    t.at('current',57,'test %al,%al|je 18|movzwl sWindows+0x32,%eax|mov %rax,%rdx|shl $0x15,%rax|'
         'cmp sWindows+0x10,%rax|sete %cl|cmpq $0x200000,sWindows+0x18|sete %al|test %al,%cl|jne 71')
    t.at('equal',71,'cmp sWindows+0xe8,%r12|jne 18|mov sWindows+0x50,%rax|cmp %rax,sWindows+0xf0|jne 18|'
         'cmpl $0x9,sWindows+0x110|jne 18|cmp sWindows+0x100,%dx|jne 18|mov sWindows+0x68,%rax|'
         'cmp %rax,sWindows+0xf8|jne 18|mov sWindows+0x44,%eax|cmp %eax,sWindows+0x114|jne 18')
    t.at('seven-words',86,'lea 0xda(%r15),%rdi|xor %eax,%eax|lea -0xaa(%rdi),%rsi|lea 0xc0(%rsi),%rcx|'
         'lea -0xa0(%rcx),%rdx|movzwl (%rsi,%rax,1),%r9d|cmp %r9w,(%rdi,%rax,1)|jne 18|'
         'mov (%rdx,%rax,4),%r10|cmp %r10,(%rcx,%rax,4)|jne 18|add $0x2,%rax|cmp $0xe,%rax|jne 91')
    t.at('scan',100,'lea sWindows+0xb0,%rsi|mov $0x38,%edx|lea 0xa0(%rsi),%rdi')
    t.transfer('scan-compare',103,'memcmp')
    t.at('holds',104,'test %eax,%eax|jne 18|mov $0x1,%edi')
    t.transfer('confirm',107,ANON+'ticketControl')
    t.dominates(107)
    t.guards(107,(39,41,49,58,72,75,77,79,82,85,93,96,105))
    t.rejects(67,107,False)
    t.transfer('unlock',19,'mutex_unlock')
    sites = t.result()
    t = Live(m,'n150_copy::PrepareDiagnostic::matchesGrant')
    t.at('pages',59,'cmpl $0x7,0x58(%rbx)|jne 11')
    t.at('diagnostic-scan',99,'lea 0x190(%rbx),%r8|mov %r8,-0x38(%rbp)')
    t.transfer('consistent',101,'n150_copy::GgttDiscovery::consistentGrant')
    t.at('scan-guard',103,'test %al,%al|je 11|mov -0x38(%rbp),%rdi|lea 0x88(%r14),%rsi|mov $0x38,%edx')
    t.transfer('scan-compare',109,'memcmp')
    t.at('grant',110,'test %eax,%eax|jne 11|cmpq $0x0,(%r14)|je 11|cmpq $0x0,0x28(%r14)|je 11|'
         'cmpw $0x1,0x8(%r14)|jne 11|movzwl 0xa(%r14),%eax|cmp %eax,%r15d|jne 11|'
         'mov 0x188(%rbx),%rax|cmp %rax,0x40(%r14)|jne 11')
    t.at('receipt',124,'mov 0x1c(%r14),%eax|lea -0x1(%rax),%edx|cmp $0x61a7f,%edx|ja 11|'
         'cmp 0x20(%r14),%rax|jae 11|cmpl $0x1,0x1c8(%rbx)|jne 11|cmpl $0x7,0x1cc(%rbx)|jne 11|'
         'cmp 0x1d0(%rbx),%r15d|jne 11|cmp %r13d,0x1d4(%rbx)|sete %r12b|cmp %r13d,%r15d|setb %al|'
         'and %eax,%r12d|cmp $0x1ff,%r13d|setbe %al|and %eax,%r12d')
    t.guards(143,list(t.proof.values()))
    print('GGTT_V4_CLOCK=PASS ticket=160 remainder=44 originals=48 scan=104 offer=192'
          ' remainder=28 deadline=32 originals=80 scan=136 grant_receipt=456 static_only')
    return sites+t.result()


def verification_groups(k,m,p,o,fixture=False):
    for obj, caller, offset in ((o,'screenLocked',24),(m,'offerWindows',32),
                                 (m,'mapWindow',48),(m,'detachWindow',56),
                                 (m,'ticketControl',40),(p,'park',64)):
        yield caller,gate_client,(obj,caller,offset)
    yield 'provider',provider,(m,fixture)
    yield 'platform_chain',platform_chain,(m,p,fixture)
    for host,native,obj in ((takeover,live_takeover,k),(issued_clock,live_issued_clock,k),
                            (ticket_proof,live_ticket_proof,k),(vendor_clock,live_vendor_clock,m),
                            (mmio_clock,live_mmio_clock,m),(confirm_clock,live_confirm_clock,m)):
        yield host.__name__,host if fixture else native,(obj,)


def verify_v4(k,m,p,o,fixture=False):
    sites = {}
    for group, check, args in verification_groups(k,m,p,o,fixture):
        events = check(*args)
        require(events, 'no verified sites for '+group)
        for obj,fn,at,label in events:
            sites.setdefault((obj, fn, at),label)
    print(f'GGTT_V4_INSTRUCTION_SITES={len(sites)}')
    return sites


def check_display(e, name='device_open'):
    # GCC in #104 inlines both SID builders. It duplicates get_module on
    # the invalid first SID path. Only the valid path can reach start_once.
    rows=e.dis(name)
    pcs=e.pcs[name]
    out,reach=cfg(rows,pcs)
    gets=list(e.lookups(rows,EXERCISE,'get_module'))
    sid=list(e.lookups(rows,SID))
    enter, reg=unique(e.refs(rows,b'%sn150_route stage=exercise_enter end\n\0'),'tagged enter')
    denied, arg=unique(e.refs(rows,b'n150_session_refused stage=panel reason=invalid_or_changed\n\0'),'SID refusal')
    require(gets==[570,712] and sid==[560,727] and (enter,reg,denied,arg)==(822,'rdi',576,'rdi'),
            'expected split lookup, twice-read SID and two messages')
    require(not list(e.refs(rows,b'n150_route stage=exercise_enter\n\0')),'stale route')
    invalid,site=gets
    log,callback,put=824,826,580
    def jump(i,op,dest):
        require(branch(rows[i],op,pcs[dest]),f'branch {i} to {dest}')
    def exact(i,*seq):
        require(rows[i:i+len(seq)]==list(seq),f'panel instructions at {i}')
    once=unique((i for i,row in enumerate(rows) if '::sExerciseChecked>' in row
                 and row.startswith('cmpb $0x0,')), 'exercise checked guard')
    require(once==469 and rows[555].startswith('movb $0x1,')
            and '::sExerciseChecked>' in rows[555], 'missing check-once latch')
    jump(470,'je',552)
    exact(561,'mov %rax,%rsi','test %rax,%rax')
    jump(563,'je',566)
    exact(564,'cmpq $0x10,-0xe0(%rbp)')
    jump(565,'je',633)
    exact(640,'cmp $0x10,%rdx')
    jump(641,'jne',637)
    for i in (666,668,673): jump(i,'je',566)
    exact(674,'movabs $0x6469735f3035316e,%rcx')
    exact(685,'cmp $0x9,%rdx')
    exact(704,'cmp %rdi,%rdx')
    jump(705,'jne',693)
    # Both use r12 (callee-saved) for exactly the same retained module.
    require(list(e.refs(rows,EXERCISE))==[(566,'r12'),(706,'r12')], 'module arguments')
    for lookup in gets:
        start=567 if lookup==invalid else 708
        exact(start,'lea -0x118(%rbp),%rsi','movq $0x0,-0x118(%rbp)','mov %r12,%rdi')
        exact(lookup+2,'mov %eax,%esi')
        require('::panelTrace(' in rows[lookup+3] and rows[lookup+3].startswith('call '),
                'panelTrace status')
        exact(lookup+4,'test %eax,%eax')
        jump(lookup+5,'jne',471)
        require(not any(not out[i] for i in reach(lookup+6,{put})), 'exit bypasses put')
    exact(718,'cmpb $0x0,-0xc0(%rbp)')
    jump(719,'je',denied)
    exact(728,'mov %rax,%rcx','test %rax,%rax')
    jump(730,'je',denied)
    exact(731,'cmpq $0x10,-0x100(%rbp)')
    jump(732,'jne',denied)
    exact(740,'cmp $0x10,%rax')
    jump(741,'jne',737)
    for i in (769,771,777):jump(i,'je',denied)
    exact(780,'movabs $0x6469735f3035316e,%rax')
    exact(807,'movw $0x20,-0x67(%rbp)','mov -0x188(%rbp),%rax',
        'mov -0x128(%rbp),%rcx','movzbl 0x0(%r13,%rax,1),%edx','cmp %dl,(%rcx,%rax,1)')
    exact(325,'and $0xfff,%ecx','mov %rcx,-0x188(%rbp)')
    jump(327,'jne',543)
    jump(812,'jne',denied)
    exact(813,'add $0x1,%rax','cmp $0x2b,%rax')
    jump(815,'jne',809)
    exact(816,'mov -0x118(%rbp),%rax','test %rax,%rax')
    jump(818,'je',869)
    exact(819,'cmpq $0x0,0x18(%rax)')
    jump(820,'je',869)
    exact(821,'mov %r13,%rsi')
    require(edge([rows[log]],'dprintf') and edge([rows[578]],'dprintf'),'route log')
    exact(825,'mov -0x118(%rbp),%rax','call *0x18(%rax)')
    exact(579,'mov %r12,%rdi')
    require(edge([rows[put]],'put_module') and rows[581]=='test %eax,%eax','exercise put')
    jump(830,'jmp',579)
    jump(872,'jmp',579)
    require({site,invalid,enter,denied,callback,put}<=reach(0),'dead panel route')
    for i in (once,555,560,563,565,640,666,668,673,site,717,719,727,730,732,740,
              769,771,777,812,815,818,820,enter,log):
        require(callback not in reach(0,{i}),f'entry bypasses gate {i}')
    for i in (invalid,denied,471,869,put):
        require(callback not in reach(i),'rejected session reaches exercise')
    require(all(callback not in reach(i) for i in out[callback]),'cycle through callback')
    require(all(put not in reach(i) for i in out[put]),'repeated module release')
    return dict(get=site,invalid=invalid,enter=enter,log=log,denied=denied,callback=callback,puts=[put])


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
    require(m and rows[start+1] == 'cmp $0x6,%ebx' and rows[start+2].startswith('ja ')
            and rows[start+4:start+7] == ['movslq (%rdx,%rbx,4),%rax', 'add %rdx,%rax', 'jmp *%rax'],
            'unexpected reportControl switch')
    base = int(m[1], 16)
    slot = 0x4e313508 - 0x4e313503
    target = base + struct.unpack('<7i', report.ptr(base, 28))[slot]
    require(target == report.pcs[name][site-9] and rows[site-5] == 'cmp $0x18,%r14'
            and rows[site-4].startswith('jne ') and rows[site+7] == 'movabs $0x1800000001,%rdi'
            and rows[site+48] == 'mov $0x18,%edx' and edge([rows[site+51]], 'user_memcpy'),
            'session ABI or user copyout')
    submission=base+struct.unpack('<7i',report.ptr(base,28))[6]
    key=b'generic/n150_offscreen_review/candidate_submission/v1\0'
    require(submission==report.pcs[name][45] and rows[46]=='cmp $0xa0,%r14'
            and branch(rows[47],'jne',0x188f) and list(report.lookups(rows,key,'get_module'))==[52]
            and rows[64]=='mov 0x18(%rdx),%rax' and rows[68]=='call *%rax'
            and rows[69]=='mov %rbx,%rdi' and edge([rows[71]],'put_module')
            and branch(rows[76],'jne',0x188f) and edge([rows[78]],'n150_valid_outcome')
            and edge([rows[84]],'n150_valid_submission') and branch(rows[87],'je',0x188f)
            and rows[88:91]==['mov $0xa0,%edx','mov %r14,%rsi','mov %r13,%rdi']
            and edge([rows[91]],'user_memcpy'),'submission record copyout')
    view=user.dis('Views::readAll')
    v=unique((i for i,r in enumerate(view) if r=='mov $0x4e313509,%esi'),'submission user read')
    require(view[v-3]=='mov $0xa0,%ecx' and edge([view[v+1]],'__ioctl'),'submission ioctl')
    print('SUBMISSION_IOCTL=0x4e313509 abi=1 size=160 dispatch+copyout')
    ledger = user.dis('inspectLedger')
    sites = [i for i, v in enumerate(ledger) if v == 'mov $0x4e313508,%esi']
    require(len(sites) == 2 and all('mov $0x18,%ecx' in ledger[i-3:i]
            and edge(ledger[i+1:i+3], '__ioctl') for i in sites), 'session ioctl clients')
    i, reg = unique(user.refs(ledger, b'candidate_session_v1=%s\n\0'), 'session line')
    require(reg == 'rdx' and edge([ledger[i+2]], 'snprintf') and edge([ledger[i+7]], 'fputs'), 'session line output')
    print('SID_IOCTL=0x4e313508 abi=1 size=24 dispatch+copyout ledger_reads=2')


def verify(folder, fixture=False):
    folder = Path(folder)
    kernel = Elf(folder/'kernel_x86_64')
    verify_kernel(kernel, fixture)
    mod = Elf(folder/'n150_offscreen_review')
    platform = Elf(folder/'n150_platform_46d4_contract')
    owner = Elf(folder/'n150_display_owner')
    checks = verify_v4(kernel, mod, platform, owner,fixture)
    if fixture:
        print('HOST_FIXTURE_ONLY=PASS excludes ISO, panel open, SID, EFI, ioctl and runtime')
        return checks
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
    print('SID panel: checked both inline 16-byte reads and 43-byte prefix')
    report = Elf(folder/'n150_run002')
    report_site = session_client(report, ANON+'reportControl')
    verify_ioctl(report, report_site, Elf(folder/'n150-candidate-report'))
    print('DEVICE_OPEN_BOOT_EXERCISE=v1 slot_offset=24')
    print('BOOT_EDGES=PASS STATIC_ONLY')
    return checks


if __name__ == '__main__':
    fixture = sys.argv[1:2] == ['--host-fixture']
    if len(sys.argv) != 2 + fixture:
        sys.exit('usage: boot-edges.py [--host-fixture] DIRECTORY_WITH_KERNEL_AND_NATIVE_ELFS')
    try:
        verify(sys.argv[-1], fixture)
    except (OSError, ValueError, struct.error, sp.CalledProcessError) as error:
        sys.exit('BOOT_EDGES=FAIL '+str(error))
