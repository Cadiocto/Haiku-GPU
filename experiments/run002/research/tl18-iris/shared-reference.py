#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile comparison data for the first uncompressed shared draw and texture."""
from hashlib import sha256
from pathlib import Path
import runpy
import struct
import sys
import layout

here = Path(__file__).resolve().parent
draw = runpy.run_path(str(here/'draw-objects.py'))
require = draw['require']


def upload(seq, layer, capacity):
    width = 32 if layer else 64
    pixels = bytearray(capacity)
    for y in range(width):
        for x in range(width):
            tile = (y//32)*(width//32)+x//32
            at = 4096*tile+(x%32//4)*512+16*(y%32)+4*(x%4)
            pixels[at:at+4] = bytes([v & 255 for v in (
                7*seq+3*x+layer*51, 13*y+5*seq+layer*73, 11*x+17*y+19*seq+layer*97,
                85*((x+y+seq) % 4) if layer else 255)])
    return pixels


def read(folder, mode, first, rules):
    stem = f'shared-uncompressed-{mode}-{first}'
    lines = (folder/(stem+'.txt')).read_text().splitlines()
    report = (folder/(stem+'-state.txt')).read_bytes()
    require(report == (folder/(stem.replace('uncompressed', 'reemit')+'-state.txt')).read_bytes(),
            're-emission changed a first-frame object or job')
    jobs = list(draw['reader']['paired'](lines))
    texture = mode == 'texture'
    require([j[1] for j in jobs] == [448, 360, 1624 if texture else 2464, 360, 1288],
            'missing shared context submission')
    meta, digest, data, primary = {}, {}, {}, {}
    idx = -1
    signals, waits, observed = [], [], []
    for line in lines:
        if line.startswith('XREQ '):
            idx += 1
            signals.append([])
            waits.append([])
            observed.append([])
        elif line.startswith('XBO '):
            n, handle, size, va, flags = map(draw['num'], line.split()[1:6])
            require(0 < size <= 2097152 and (idx, n) not in meta, 'duplicate or invalid object')
            meta[idx,n] = handle, size, va, flags
        elif line.startswith('XFENCE '):
            _, num, op = line.split()
            (signals if op == '2' else waits)[idx].append(int(num))
        elif line.startswith('XPIPE '):
            observed[idx].append(tuple(map(draw['num'], line.split()[1:])))
    require(all(len(s) == 1 for s in signals) and len({s[0] for s in signals}) == 5
            and waits == [[], [], [], [], signals[2]+signals[3]+signals[0]], 'sync chain')
    idx = -1
    for line in report.decode().splitlines():
        terms = line.split()
        if terms[0] == 'CONTEXT':
            idx += 1
        elif terms[0] == 'PRIMARY':
            primary[idx] = terms[2]
        elif terms[0] == 'READ_ONLY':
            n, h, size, va, flags = map(draw['num'], terms[1:6])
            key = idx, n
            require(key not in data and not flags & 4 and meta[key] == (h, size, va, flags),
                    'incorrect read-only object')
            digest[key] = terms[6]
            buf = data[key] = bytearray(size)
            last = -1
        elif terms[0] == 'LINE':
            pos = int(terms[1])
            require(last < pos <= len(buf)-64 and not pos % 64 and len(terms[2]) == 128,
                    'bad sparse extent')
            buf[pos:pos+64] = bytes.fromhex(terms[2])
            last = pos
    for key, desc in meta.items():
        require(bool(desc[3] & 4) == (key not in data), 'incorrect permission')
        if key in data:
            require(sha256(data[key]).hexdigest() == digest[key], 'object digest')
    for index, (job, length, fine) in enumerate(jobs):
        batch = data[index,0][:length]
        require(not any(data[index,0][length:]) and sha256(batch).hexdigest() == primary[index],
                'nonzero padding or changed batch')
        writes = [(at, *args) for at, n, word, name, args in layout.walk(batch, rules)
                  if args and args[0]]
        draw['post_sync'](job, fine, writes, observed[index])
        require(len(writes) == [3, 3, 6 if texture else 7, 3, 5][index], 'post-sync count')
    target = 5 if texture else 7
    require(meta[2,target][:3] == meta[4,5][:3] and not any(data[4,5])
            and meta[0,3] == meta[4,11] and meta[0,2] == meta[2,10] == meta[4,10]
            and not any(data[2,10]) and not any(data[4,10]), 'owner or AUX drift')
    # The no-op driver leaves the shared image empty. The kernel checks the
    # actual rendered surface and output, never this placeholder.
    if texture:
        for i in (7,8):
            require(data[2,i] == upload(first, i-7, len(data[2,i])), 'texture upload')
    else:
        require(data[2,3][0] == first, 'uniform')
    # The reader is missing its original context after STOP. Compare against
    # the reconstructed private batch, omitting the prior final fence.
    merged = data[0,0][:420]+data[4,0][:1284]
    require(len(merged) == 1704 and list(layout.walk(merged, rules))[-1][3] ==
            'MI_BATCH_BUFFER_END', 'invalid cold reader')
    data[4,0][:1704] = merged
    return meta, data


def generate(folder, xml):
    rules = list(layout.schema(xml.resolve()))
    print('''// SPDX-License-Identifier: MIT
// Mesa 236dab66a3. Generated by research/tl18-iris/shared-reference.py.
// Comparison only. Never copy these data to a hardware command stream.
#ifndef RENKU_RUN002_SHARED_DATA_H
#define RENKU_RUN002_SHARED_DATA_H
namespace n150_copy { namespace shared_ref {
struct Line { unsigned offset; uint32_t words[16]; };
struct Object { uint64_t va; unsigned size,first,count; bool write; };
constexpr Line lines[]={''')
    count, groups = 0, {}
    for mode in ('draw', 'texture'):
        meta, data = read(folder, mode, 1, rules)
        other, second = read(folder, mode, 17, rules)
        texture = mode == 'texture'
        changed = {(2,7), (2,8)} if texture else {(2,3)}
        require(meta == other and data.keys() == second.keys() and
                {k for k in data if data[k] != second[k]} == changed, 'unexpected variant')
        if not texture:
            require(data[2,3][1:] == second[2,3][1:], 'uniform size')
        for job in (2,4):
            group = mode+('Writer' if job == 2 else 'Reader')
            rows = groups[group] = []
            for n in range(12):
                key = job, n
                _, size, va, flags = meta[key]
                first = count
                if key in data and not (texture and key in changed):
                    for at in range(0, size, 64):
                        words = struct.unpack_from('<16I', data[key], at)
                        if any(words):
                            print('\t{%u,{' % at + ','.join(hex(x) for x in words) + '}},')
                            count += 1
                rows.append('\t{0x%xULL,%u,%u,%u,%s},' % (va, size, first, count-first,
                                                         'true' if flags & 4 else 'false'))
    print('};')
    for group, rows in groups.items():
        print('constexpr Object '+group+'[]={')
        print('\n'.join(rows))
        print('};')
    print('} }\n#endif')


if __name__ == '__main__':
    generate(*map(Path, sys.argv[1:]))
