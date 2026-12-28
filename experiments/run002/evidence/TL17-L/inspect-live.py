#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only CP37-D anyboot disks. Requires Python 3 and libzstd, no mounts.
Layouts from RenkuOS/Source 1bc93cc8 bfs.h, HPKGDefsPrivate.h, HPKGDefs.h,
PackageAttributes.h and PackageFileHeapReader.cpp. Deliberately limited to
the build's FAT12, direct BFS extents and HPKG v2 zstd format.
"""
import ctypes as C
import hashlib
import mmap
import re
import struct
import sys
import zipfile
from pathlib import Path


def check(ok, label):
    if not ok:
        raise ValueError(label)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def u16(data, n):
    return struct.unpack_from('<H', data, n)[0]


def efi(d):
    check(d[54:62] == b'FAT12   ' and u16(d, 11) == 512, 'ESP FAT12')
    block = 512 * d[13]
    start, size = 512 * u16(d, 14), 512 * u16(d, 22)
    fat = d[start:start+size]
    check(d[16] == 2 and d[start+size:start+2*size] == fat, 'FAT mirrors')
    start += 2 * size
    end = start + 32 * u16(d, 17)
    folder = d[start:end]
    for part in (b'EFI        ', b'BOOT       ', b'BOOTX64 EFI'):
        entry, = [folder[p:p+32] for p in range(0, len(folder), 32)
                  if folder[p:p+11] == part]
        c = u16(entry, 26)
        used, chunks = set(), []
        while c < 0xff8:
            check(2 <= c < 0xff0 and c not in used, 'FAT chain')
            used.add(c)
            p = end + (c - 2) * block
            check(p + block <= len(d), 'FAT bounds')
            chunks.append(d[p:p+block])
            c = (u16(fat, c*3//2) >> (4*(c % 2))) & 4095
        folder = b''.join(chunks)
    length, = struct.unpack_from('<I', entry, 28)
    check(folder[:2] == b'MZ' and len(folder)-block < length <= len(folder), 'EFI')
    return folder[:length]


def bfs(d):
    check(d[512:528] == b'N150CandidateLab' and d[544:548] == b'1SFB', 'BFS')
    size, shift = struct.unpack_from('<II', d, 552)
    ag, = struct.unpack_from('<I', d, 588)
    check(size == 1 << shift == 2048 and ag == 14, 'BFS geometry')

    def run(p):
        a, b, count = struct.unpack_from('<IHH', d, p)
        offset = ((a << ag)+b)*size
        check(offset+size*count <= len(d), 'BFS extent')
        return offset, size*count

    def path(p):
        names = []
        for _ in range(16):
            check(d[p:p+4] == b'\xd9\x0a\xbe\x3b' and run(p+4) == (p, size), 'inode')
            parent, _ = run(p+44)
            if parent == p:
                return '/'.join(reversed(names))
            check(d[p+232:p+236] == b'RTSC' and d[p+240] == 19, 'BFS file name')
            names.append(d[p+244:p+244+u16(d, p+238)].decode())
            p = parent
        raise ValueError('BFS depth')

    files = {}
    for p in range(0, len(d), size):
        if d[p:p+4] != b'\xd9\x0a\xbe\x3b' or run(p+4) != (p, size):
            continue  # in particular do not count journal copies
        if not d[p+244:p+270].startswith((b'haiku-', b'UserBootscript\0')):
            continue
        name = path(p)
        if not (re.fullmatch(r'system/packages/haiku-[^/]+\.hpkg', name)
                or name == 'home/config/settings/boot/UserBootscript'):
            continue
        n, = struct.unpack_from('<Q', d, p+208)
        spans = [run(q) for q in range(p+72, p+168, 8)]
        check(name not in files and 0 < n <= sum(s for _, s in spans), name)
        files[name] = b''.join(d[x:x+s] for x, s in spans)[:n]
        print('BFS', name, n, sha(files[name]))
    check(len(files) == 2, 'package and startup')
    script = files.pop('home/config/settings/boot/UserBootscript')
    return files.popitem()[1], script


def hpkg(raw):
    magic, h, v, n, minor, algo, block, packed, total, attrs = struct.unpack_from(
        '>4sHHQHHIQQI', raw)
    length, strings, count = struct.unpack_from('>QQQ', raw, 56)
    check((magic, h, v, minor, algo, block) == (b'hpkg', 80, 2, 1, 2, 65536)
          and n == len(raw) == h+packed and 0 < total < 512*1024**2, 'HPKG')
    chunks = (total-1)//block
    last = n-2*chunks
    sizes = [1+x for x in struct.unpack_from('>%dH' % chunks, raw, last)]
    sizes.append(last-h-sum(sizes))
    zstd = C.CDLL('libzstd.so.1').ZSTD_decompress
    zstd.argtypes = [C.c_void_p, C.c_size_t, C.c_char_p, C.c_size_t]
    zstd.restype = C.c_size_t
    out = C.create_string_buffer(block)
    heap = bytearray()
    for size in sizes:
        needed = min(block, total-len(heap))
        check(0 < size <= needed, 'compressed chunk')
        data = raw[h:h+size]
        if size != needed:
            check(zstd(out, needed, data, size) == needed, 'zstd')
            data = out.raw[:needed]
        heap.extend(data)
        h += size
    check(h == last and len(heap) == total and strings < length < total-attrs, 'heap')
    base = total-attrs-length
    table = heap[base:base+strings].split(b'\0')
    check(len(table) == count+2 and table[-2:] == [b'', b''], 'strings')
    pos = base+strings
    files = {}

    def leb():
        nonlocal pos
        value = 0
        for bit in range(0, 64, 7):
            x = heap[pos]
            pos += 1
            value |= (x & 127) << bit
            if x < 128:
                return value
        raise ValueError('attribute')

    def walk(name, depth=0):
        nonlocal pos
        check(depth < 64, 'TOC depth')
        while True:
            tag = leb()-1
            if tag < 0:
                return
            key, kind, enc = tag & 127, tag >> 7 & 7, tag >> 11
            if kind in (1, 2) and enc <= 3:
                val = int.from_bytes(heap[pos:pos+(1<<enc)], 'big')
                pos += 1 << enc
            elif kind == 3 and enc <= 1:
                if enc:
                    val = table[leb()].decode()
                else:
                    stop = heap.index(0, pos)
                    val = heap[pos:stop].decode()
                    pos = stop+1
            elif kind == 4 and enc <= 1:
                size = leb()
                if enc:
                    offset = leb()
                    check(offset+size <= base, 'heap file')
                else:
                    offset = pos
                    pos += size
                val = memoryview(heap)[offset:offset+size]
            else:
                raise ValueError('attribute encoding')
            child = name
            if key == 0:
                child = (name+'/' if name else '') + val
                check(child not in files, 'duplicate '+child)
                files[child] = {}
            elif key == 11:
                child = None  # extended attributes have their own DATA
            elif name and key in (1, 13, 14):
                check(key not in files[name], name)
                files[name][key] = val
            if tag & 1024:
                walk(child, depth+1)
    walk('')
    check(pos == total-attrs, 'TOC end')
    return files


def inspect(disk, diag, source):
    with open(disk, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as d:
        check(sha(d) == diag.read('RenkuOS-N150-BCS0-Live.iso.sha256').decode().split()[0],
              'ISO hash')
        check(d[510:512] == b'\x55\xaa' and d[32769:32774] == b'CD001', 'MBR+ISO')
        parts = {}
        for p in range(446, 510, 16):
            kind = d[p+4]
            if not kind:
                continue
            x, n = struct.unpack_from('<II', d, p+8)
            check(x*n and (x+n)*512 <= len(d) and kind not in parts, 'partition')
            parts[kind] = d[x*512:(x+n)*512]
        loader = efi(parts[0xef])
        check(sha(loader) == diag.read('BCS0-EFI-LOADER.txt').decode().splitlines()[1].split()[0], 'loader')
        print('PASS ESP BOOTX64.EFI', len(loader), sha(loader))
        package, startup = bfs(parts[0xeb])
    capture = (source/'kernel/live-capture-bcs0.sh').read_bytes().rstrip()
    check(startup.count(b'CP37D_BCS0_CAPTURE_BEGIN') == 1 and startup.endswith(capture+b'\n'),
          'capture script')
    files = hpkg(package)
    paths = diag.read('package-static/HPKG-PATHS.txt').decode().splitlines()
    check(sorted(paths) == sorted(files), 'HPKG inventory')
    print('PASS HPKG inventory', len(paths))
    launch = bytes(files['data/user_launch/user'][13])
    check(launch.count(b'~/config/settings/boot/UserBootscript') == 1
          and re.search(rb'UserBootscript\s+on initial_volumes_mounted', launch), 'launch')
    print('PASS single launch hook and exact report collector')
    kernel = files['kernel_x86_64'][13]
    check(sha(kernel) == diag.read('native/KERNEL-SHA256').decode().split()[0], 'kernel')
    print('PASS kernel', sha(kernel))
    build = diag.read('BCS0-BUILD.txt').splitlines()[0].split(b'=')[1]
    binaries = [s.split()[-1] for s in diag.read('native/BCS0-NATIVE-INVENTORY.txt').decode().splitlines()
                if s.startswith('ELF64_X86_64 PASS ')]
    check(len(binaries) == len(set(binaries)) == 9, 'native inventory')
    for b in binaries:
        path, = [p for p in paths if p.endswith('/'+b) and 13 in files[p]]
        content = bytes(files[path][13])
        check(content[:6] == b'\x7fELF\x02\x01' and content == diag.read('native/'+b), path)
        if b in ('n150-candidate-report', 'n150_offscreen_review'):
            check(build in content, 'BUILD')
        print('PASS', path, sha(content))
    for line in (source/'evidence/RC2-image.sha256').read_text().splitlines():
        digest, member = line.split()
        check(sha(diag.read('package-static/'+member+'.baseline')) == digest, member)
        if member.endswith('.accelerant'):
            check(sha(files['add-ons/accelerants/'+member][13]) == digest, member)
    check('add-ons/kernel/drivers/bin/intel_extreme' not in files, 'competing owner')
    alias = 'add-ons/kernel/drivers/dev/graphics/intel_extreme_n150_candidate'
    check(files[alias][14] == '../../bin/intel_extreme_n150_candidate', alias)
    app = bytes(files['servers/app_server'][13])
    print('PASS RC2 3/3 baseline, 2 packaged accelerants, single candidate owner')
    print('app_server', sha(app), 'render path', b'/dev/misc/n150_render' in app)
    print('BUILD', build.decode(), 'PHYSICAL_GPU=NOT_RUN')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit('usage: inspect-live.py DISK.iso EVIDENCE.zip BUILD_TREE/experiments/run002')
    with zipfile.ZipFile(sys.argv[2]) as diag:
        check(diag.testzip() is None and len(set(diag.namelist())) == len(diag.namelist()), 'diagnostics')
        inspect(sys.argv[1], diag, Path(sys.argv[3]))
