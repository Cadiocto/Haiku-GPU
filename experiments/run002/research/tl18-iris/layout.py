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
        for pos, n, header, name, args in walk(data, rules):
            print('INST', pos, n, hex(header), name, *(hex(x) for x in args), flush=True)
            if args and args[0]:
                actual.append((pos, *args))
        if not actual or actual != pipes:
            raise ValueError('PIPE_CONTROL offsets or contents differ')
    print('GEN120_BOUNDARIES=PASS INDIRECT_STATE=NOT_VALIDATED GPU=NOT_RUN')


if __name__ == '__main__':
    report(*map(Path, sys.argv[1:]))
