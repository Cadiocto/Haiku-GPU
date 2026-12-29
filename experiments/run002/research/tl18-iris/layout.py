# SPDX-License-Identifier: MIT
"""Use the pinned XML to check command boundaries in the CPU sample only."""
from pathlib import Path
import struct
import sys


def schema(directory):
    sys.path.insert(0, str(directory))
    from intel_genxml import GenXml
    xml = GenXml(directory/'gen120.xml', True)
    xml.filter_engines({'render'})
    for item in xml.et.findall('instruction'):
        mask = value = size_mask = 0
        for field in item.findall('field'):
            if field.get('dword') != '0':
                continue
            hi, lo = map(int, field.get('bits').split(':'))
            bits = ((2 << hi) - 1) ^ ((1 << lo) - 1)
            if field.get('name') == 'DWord Length':
                if lo != 0:
                    raise ValueError(item.get('name'))
                size_mask = bits
            elif (item.get('name') in ('3DPRIMITIVE', '3DPRIMITIVE_EXTENDED')
                  and field.get('name') == 'Extended Parameters Present'):
                # Both opcodes occupy the same upper half of DW0 (Gen12).
                extended = int(item.get('name') == '3DPRIMITIVE_EXTENDED')
                if lo != 11 or hi != lo or int(field.get('default', '0'), 0) != extended:
                    raise ValueError('primitive selector disagrees with XML')
                mask |= bits
                value |= extended << lo
            elif lo >= 16 and field.get('default') is not None:
                mask |= bits
                value |= int(field.get('default'), 0) << lo
        if not mask or value & ~mask:
            raise ValueError(item.get('name'))
        yield mask, value, size_mask, int(item.get('bias', 0)), int(item.get('length', 0)), item.get('name')


def walk(data, rules):
    if not data or len(data) % 8:
        raise ValueError("invalid batch alignment")
    pos = 0
    while pos < len(data):
        header, = struct.unpack_from('<I', data, pos)
        choices = [r for r in rules if header & r[0] == r[1]]
        if len(choices) != 1:
            raise ValueError(f'undecodable at {pos} DW0={header:#x}, {[r[-1] for r in choices]}')
        _, _, lm, bias, fixed, name = choices[0]
        n = (header & lm) + bias if lm else fixed
        if name in ('3DPRIMITIVE', '3DPRIMITIVE_EXTENDED') and n != fixed:
            raise ValueError('primitive length disagrees with selector')
        if n < max(1, fixed) or pos + n*4 > len(data):
            raise ValueError(f'bad length {pos} {name} words={n}')
        if name == 'MI_BATCH_BUFFER_END':
            if header != 0x05000000 or data[pos+4:] not in (b'', bytes(4)):
                raise ValueError('bad batch end')
            yield pos, n, header, name, ()
            return
        if name == 'MI_NOOP' and header:
            raise ValueError('nonempty noop')
        if name == 'MI_BATCH_BUFFER_START':
            raise ValueError('indirect batch')
        args = ()
        if name == 'PIPE_CONTROL':
            if n != 6:
                raise ValueError('bad PIPE_CONTROL length')
            flags, addr, lo, hi = struct.unpack_from('<IQII', data, pos+4)
            args = ((flags >> 14) & 3, addr, flags, lo, hi)
        yield pos, n, header, name, args
        pos += 4*n
    raise ValueError('missing end')


def fields(data, pos, n, name):
    """Emit diagnostic fields for the synthetic OS-independent probe only."""
    words = struct.unpack_from(f'<{n}I', data, pos)
    if name == 'MI_LOAD_REGISTER_IMM':
        if n < 3 or not n % 2:
            raise ValueError('bad register pair count')
        for reg, value in zip(words[1::2], words[2::2]):
            if reg & ~0x7ffffc:
                raise ValueError('register offset out of range')
            yield 'REGISTER', reg, value
    elif name == 'MI_SEMAPHORE_WAIT':
        if n != 4 or words[0] & (1 << 22):
            raise ValueError('unexpected semaphore format')
        yield ('POLL_REGISTER' if words[0] & (1 << 16) else 'POLL_PPGTT',
               words[2] | words[3] << 32, words[1], words[0] >> 12 & 7)
    elif name == 'GPGPU_WALKER':
        if n != 15 or words[0] & 0x500:
            raise ValueError('indirect or conditional dispatch')
        yield 'WALK', words[1], words[2], words[3], words[7], words[10], words[12]
    elif name in ('STATE_BASE_ADDRESS', 'MEDIA_CURBE_LOAD', 'MEDIA_INTERFACE_DESCRIPTOR_LOAD',
                  '3DSTATE_BINDING_TABLE_POOL_ALLOC', 'MEDIA_VFE_STATE'):
        yield (name, *words[1:])


def resources(folder, rows, batch):
    """Report only the fixed no-op compute probe's indirect state."""
    from hashlib import sha256
    ranges = []
    # snapshot.c writes only request 2. Its indices are local to that
    # request. In request 1, index 2 identifies AUX instead of the BT.
    starts = [i for i, line in enumerate(rows) if line.startswith('XREQ ')]
    if len(starts) != 2:
        raise ValueError('missing compute request')
    for line in rows[starts[1]+1:]:
        if line == 'XEND':
            break
        if not line.startswith('XBO '):
            continue
        idx, _, size, va, flags, *_ = map(lambda x: int(x, 0), line.split()[1:])
        if not idx or flags & 4 or size not in (65536, 524288, 2097152):
            continue
        data = (folder/'state'/str(idx)).read_bytes()
        if len(data) != size:
            raise ValueError('state object size changed')
        ranges.append((va, data))
        print('STATE_HASH', idx, hex(va), size, sha256(data).hexdigest())

    def load(va, count, label):
        for base, data in ranges:
            if base <= va and va + count*4 <= base + len(data):
                values = struct.unpack_from(f'<{count}I', data, va-base)
                print('STATE', label, hex(va), *(hex(v) for v in values))
                return values
        print('STATE_UNRESOLVED', label, hex(va))
        return ()

    base = batch['STATE_BASE_ADDRESS']
    pool = batch['3DSTATE_BINDING_TABLE_POOL_ALLOC']
    surface = (base[4] & ~4095) | base[5] << 32
    dynamic = (base[6] & ~4095) | base[7] << 32
    binding = (pool[1] & ~4095) | pool[2] << 32
    load(dynamic + batch['MEDIA_CURBE_LOAD'][3], 16, 'CURBE')
    desc = load(dynamic + batch['MEDIA_INTERFACE_DESCRIPTOR_LOAD'][3], 8, 'IDD')
    if not desc:
        raise ValueError('missing descriptor')
    # Report the object containing compiler output, never raw shader bytes.
    program = ((base[10] & ~4095) | base[11] << 32) + ((desc[0] & ~63) | desc[1] << 32)
    kernels = [(va, data) for va, data in ranges if va <= program and program+64 <= va+len(data)]
    if len(kernels) != 1:
        raise ValueError('missing or ambiguous instruction BO')
    va, code = kernels[0]
    if not any(code[program-va:program-va+64]):
        raise ValueError('empty instruction prefix')
    print('PROGRAM_OBJECT', hex(program), program-va, len(code), sha256(code).hexdigest())
    # Mesa 236dab66, iris_genx_macros.h, IRIS_BT_OFFSET_SHIFT=3.
    table = binding + ((desc[4] & 0xffe0) << 3)
    entries = load(table, 8, 'BT_PREFIX')
    for i, pointer in enumerate(entries):
        if pointer:
            load(surface+pointer, 16, 'SURFACE'+str(i))


def rcs_aux(packets):
    """Fixed CPU probe with only RCS0. Do not match by byte offset or length."""
    base = [(n, q) for n, q in enumerate(packets) if q[0] == 0x11000003]
    if len(base) != 1 or base[0][1][1::2] != (0x4200, 0x4204):
        raise ValueError('missing or ambiguous GFX AUX base')
    waits = [n for n, q in enumerate(packets) if q[0] >> 23 == 0x1c]
    writes = [n for n, q in enumerate(packets)
              if q[0] == 0x11000001 and q[1] in (0x4208, 0x42c8)]
    if (len(waits) != 1 or writes != [waits[0]-1] or writes[0] <= base[0][0]
            or packets[writes[0]] != (0x11000001, 0x4208, 1)
            or packets[waits[0]] != (0xe01c002, 0, 0x4208, 0)):
        raise ValueError('compute AUX request/poll inconsistent with physical RCS0')
    print('RCS_AUX_PAIR=PASS base=0x4200 request=0x4208 poll=0x4208')
    return base[0][1][2] | base[0][1][4] << 32


def report(xml, folder, trace):
    rules = list(schema(xml))
    groups = []
    for line in trace.read_text().splitlines():
        if line.startswith('XREQ '):
            groups.append((int(line.split()[3]), []))
        elif line.startswith('XPIPE '):
            groups[-1][1].append(tuple(int(t, 0) for t in line.split()[1:]))
    if len(groups) != 2:
        raise ValueError('expected two reference batches')
    for i, (length, pipes) in enumerate(groups):
        data = (folder/f'batch{i}').read_bytes()
        if len(data) != length:
            raise ValueError('batch size changed')
        print('BATCH', i, length, flush=True)
        actual = []
        batch = {}
        packets = []
        for pos, n, header, name, args in walk(data, rules):
            print('INST', pos, n, hex(header), name, *(hex(x) for x in args), flush=True)
            words = struct.unpack_from(f'<{n}I', data, pos)
            batch[name] = words
            packets.append(words)
            if name != 'PIPE_CONTROL' and n > 1:
                print('OPERANDS', pos, *(hex(v) for v in words[1:]), flush=True)
            for label, *values in fields(data, pos, n, name):
                print('FIELD', pos, label, *(hex(v) for v in values), flush=True)
            if args and args[0]:
                actual.append((pos, *args))
        if not actual or actual != pipes:
            raise ValueError('PIPE_CONTROL offsets or contents differ')
    aux = rcs_aux(packets)
    last = trace.read_text().split('XREQ ')[-1].splitlines()
    ids = [row.split()[1] for row in last if row.startswith('XBO ')
           and int(row.split()[4], 0) == aux and not (int(row.split()[5], 0) & 4)]
    if len(ids) != 1:
        raise ValueError('missing or ambiguous AUX allocation')
    memory = (folder/'state'/ids[0]).read_bytes()
    if len(memory) != 2 << 20:
        raise ValueError('unexpected cold AUX allocation size')
    print('AUX_OBJECT', hex(aux), len(memory), 'nonzero_bytes', len(memory)-memory.count(b'\0'))
    resources(folder, trace.read_text().splitlines(), batch)
    print('GEN120_BOUNDARIES=PASS INDIRECT_STATE=NOT_VALIDATED GPU=NOT_RUN')


if __name__ == '__main__':
    report(*map(Path, sys.argv[1:]))
