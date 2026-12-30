#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile a constant comparison table, never copy reference commands to GPU memory."""
from hashlib import sha256
from pathlib import Path
import struct
import sys


def require(ok, why):
    if not ok:
        raise ValueError(why)


def inputs(folder, seed, scene='triangle'):
    trace = (folder/f'{scene}-objects-{seed}.txt').read_text().splitlines()
    require(trace == (folder/f'{scene}-objects-{seed}.txt.first').read_text().splitlines(),
            'changed object observations')
    ref = folder/f'{scene}-reference-{seed}.txt'
    require(ref.read_bytes() == Path(str(ref)+'.first').read_bytes(), 'non-reproducible inputs')
    meta = {}
    batch = -1
    for row in trace:
        if row.startswith('BATCH '):
            batch += 1
        if row.startswith('PRIVATE_BO '):
            _, n, handle, size, va, flags, digest = row.split()
            meta[batch, int(n)] = (int(handle), int(size), int(va, 0), int(flags, 0), digest)
    require(batch == 1 and 'unresolved 0 ' in trace[-1], 'incomplete pointer graph')
    blobs = {}
    for row in ref.read_text().splitlines():
        terms = row.split()
        if terms[0] == scene.upper()+'_JOB':
            batch = int(terms[1])
            require(batch in (0, 1) and terms[2] == ('render', 'compute')[batch], 'wrong slot')
            size = int(terms[3])
            if not batch:
                render = size
            else:
                require(size == 360, 'compute initialization')
        elif terms[0] == 'READ_ONLY':
            _, n, handle, size, va, flags, digest = terms
            key = batch, int(n)
            require(key not in blobs and not int(flags, 0) & 4 and
                    (int(handle), int(size), int(va, 0), int(flags, 0), digest) == meta[key] and
                    4096 <= int(size) <= 2097152, 'reference geometry')
            data = blobs[key] = bytearray(int(size))
            prior = -64
        else:
            field, where, block = terms
            at = int(where)
            require(field == 'LINE' and prior < at <= len(data)-64 and not at % 64 and
                    len(block) == 128, 'reference extent')
            prior = at
            data[at:at+64] = bytes.fromhex(block)
    for k, item in meta.items():
        require(item[1] % 4096 == 0 and item[2] % 4096 == 0 and item[2] < 2**39 and
                bool(item[3] & 4) == (k not in blobs), 'inconsistent access')
        if k in blobs:
            require(sha256(blobs[k]).hexdigest() == item[4], 'bad input hash')
    return render, meta, blobs, trace


def check_depth(data, meta):
    """Reconstruct the relationships directly, including archives made before the XML fix."""
    batch = data[0, 0]
    _, capacity, color, flags, _ = meta[0,6]
    _, length, output, access, _ = meta[0,9]
    require((capacity, length) == (262144, 65536) and flags & access & 4, 'output roles')
    # GFX12 Y-major RGBA8 and D24_X8 occupy disjoint 64 KiB slices of the same slab.
    for offset, mocs in ((1168, 0x60), (2828, 4)):
        cmd, mode, base, size, policy, tail, pitch = struct.unpack_from('<IIQ4I', batch, offset)
        require((cmd, mode, base, size, policy, tail, pitch) ==
                (0x78050006, 0x330001ff, color+65536, 0xfe00fe, mocs, 1<<26, 32),
                'D24 layout, store or compression drift')
    for offset in (2008, 3668):
        require(struct.unpack_from('<8I', batch, offset) ==
                (0x78050006, 0xe1000000, 0, 0, 0, 4, 0, 0), 'depth unbind')
    # WM_DEPTH_STENCIL selects LESS and enables both test and writes. The
    # following stencil-only update must leave the depth state untouched.
    require(struct.unpack_from('<4I', batch, 2772) == (0x784e0102, 0x100143, 0, 0)
            and struct.unpack_from('<4I', batch, 2804) == (0x784e1e02, 0, 0, 0), 'Z test drift')
    for at, address in ((192, color), (256, color), (448, color), (320, output)):
        require(struct.unpack_from('<Q', data[0,4], at+32)[0] == address, 'color/PBO address')
    require(meta[0,11] == meta[1,2] and meta[0,1] == meta[1,1]
            and not any(data[0,11]), 'setup AUX/WA identity')


def generate(folder, scene='triangle'):
    render, meta, data, trace = inputs(folder, 1, scene)
    other, variant, second, _ = inputs(folder, 17, scene)
    require(render == other and meta.keys() == variant.keys() and data.keys() == second.keys(),
            'changed object set')
    require(all(v[:4] == variant[k][:4] for k, v in meta.items()), 'changed mapping')
    diff = [(k, pos) for k, v in data.items() if v != second[k]
            for pos, (x, y) in enumerate(zip(v, second[k])) if x != y]
    require(len(diff) == 1 and diff[0][0][0] == 0, 'expected one color change')
    key, pos = diff[0]
    require((data[key][pos], second[key][pos]) == (1, 3 if scene=='blend' else 17), 'uniform')
    require(not any(data[0, 0][render:]) and not any(data[1, 0][360:]), 'batch padding')
    profiles = {'triangle': (3032, 3, 14, 7, 9), 'blend': (2192, 4, 14, 5, 8),
                'depth': (3984, 2, 13, 6, 11)}
    require(scene in profiles, 'unexpected shader')
    size, uniform, count, target, syncs = profiles[scene]
    expected = {1, target, count-4, count-1}
    require((render, key, pos) == (size, (0, uniform), 0)
            and set(meta) == {(0, i) for i in range(count)} | {(1, i) for i in range(4)}
            and {i for n,i in meta if not n and (n,i) not in data} == expected
            and {i for n,i in meta if n and (n,i) not in data} == {1,3}, 'role drift')
    if scene == 'depth':
        check_depth(data, meta)
        check_depth(second, variant)
    for index in expected - {1}:
        for record in (meta, variant):
            require(record[0,index][-1] == sha256(bytes(record[0,index][1])).hexdigest(),
                    'nonempty initial target')
    writes = [row for row in trace if row.startswith('POST_SYNC ')]
    require(writes == ['POST_SYNC '+str(syncs)+' wa 0x7effdff080 fine 0x7effdfe000',
                       'POST_SYNC 3 wa 0x7effdff080 fine 0x7effddb000'], 'post-sync drift')
    puts = print
    puts('// SPDX-License-Identifier: MIT')
    puts('// Mesa 236dab66a3. Generated by research/tl18-iris/triangle-reference.py.')
    puts('// Comparison only. All holes are mandatory zeros. Never used as GPU input.')
    guard = 'RENKU_RUN002_RCS_'+scene.upper()+'_DATA_H'
    puts('#ifndef '+guard+'\n#define '+guard)
    puts('namespace n150_copy { namespace '+scene+'_ref {')
    puts(f'constexpr unsigned bytes={render},uniformBo={key[1]},uniformAt={pos};')
    puts('struct Line { unsigned offset; uint32_t words[16]; };')
    puts('struct Object { uint64_t va; unsigned size,first,count; bool write; };')
    puts('constexpr Line lines[]={')
    rows = []
    count = 0
    for (batch, i), (_, size, va, flags, _) in meta.items():
        first = count
        if batch:
            break
        if (batch, i) in data:
            blob = data[batch, i]
            for at in range(0, size, 64):
                words = struct.unpack_from('<16I', blob, at)
                if any(words):
                    puts('\t{%u,{' % at + ','.join(hex(x) for x in words) + '}},')
                    count += 1
        rows.append('\t{0x%xULL,%u,%u,%u,%s},' % (va, size, first, count-first,
                                                    'true' if flags & 4 else 'false'))
    puts('};\nconstexpr Object objects[]={')
    puts('\n'.join(rows))
    puts('};\nconstexpr unsigned count=sizeof(objects)/sizeof(objects[0]);')
    puts('} }\n#endif')


if __name__ == '__main__':
    if len(sys.argv) not in (2,3) or (len(sys.argv)==3 and sys.argv[2] not in ('blend', 'depth')):
        raise SystemExit('usage: triangle-reference.py TRACE [blend|depth]')
    generate(Path(sys.argv[1]), *sys.argv[2:])
