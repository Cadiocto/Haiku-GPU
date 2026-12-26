#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only the RenkuOS anyboot layout, without mounting BFS or running guest code.
Adapted from the MIT TL06 checks/hpkg96.py reader. Compression 2 uses host libzstd.
Format references at RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d:
BFS bfs.h, BPlusTree.h and package/hpkg HPKGDefsPrivate.h, PackageAttributes.h,
PackageFileHeapReader.cpp, PackageFileHeapAccessorBase.cpp and PackageReaderImpl.cpp.
"""
import ctypes
import hashlib
import posixpath
import struct
import zlib
from functools import lru_cache


@lru_cache(maxsize=1)
def decoder():
    fn = ctypes.CDLL('libzstd.so.1').ZSTD_decompress
    fn.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
    fn.restype = ctypes.c_size_t
    return fn


def require(b,msg):
    if not b:
        raise ValueError(msg)
def sha(d):
    return hashlib.sha256(d).hexdigest()

class BFS:
    def __init__(self, raw):
        require(raw[510:512] == b'\x55\xaa', 'MBR signature')
        parts = [struct.unpack_from('<II', raw, i+8)
                 for i in range(446, 510, 16) if raw[i+4] == 0xeb]
        require(len(parts) == 1, 'unique BFS partition')
        start, length = parts[0]
        self.raw, self.base = raw, start * 512
        require(start and length and (start+length)*512 <= len(raw), 'BFS partition')
        sb = raw[self.base+512:self.base+1024]
        m1, endian, bs, shift, blocks = struct.unpack_from('<IIIIQ', sb, 32)
        m2, _, ag = struct.unpack_from('<III', sb, 68)
        m3, = struct.unpack_from('<I', sb, 112)
        require((m1, m2, m3) == (0x42465331, 0xdd121031, 0x15b6830e), 'BFS magic')
        require(endian == 0x42494745 and 9 <= shift <= 16 and bs == 1 << shift
                and 0 < blocks*bs <= length*512 and 1 <= ag <= 31, 'BFS geometry')
        self.bs, self.blocks, self.ag = bs, blocks, ag
        self.root, size = self.run(sb, 116)
        require(size == 1, 'root inode')
        print('BFS_OFFSET=%d BLOCK_SIZE=%d ROOT_INODE=%d' % (self.base, bs, self.root))

    def run(self, buf, off):
        group, index, length = struct.unpack_from('<iHH', buf, off)
        start = (group << self.ag) + index
        require(0 <= start <= start + length <= self.blocks, 'BFS block run')
        return start, length

    def extent(self, start, blocks):
        require(0 < start < start+blocks <= self.blocks, 'BFS extent')
        off = self.base + start*self.bs
        return self.raw[off:off+blocks*self.bs]

    def stream(self, inode, directory=False):
        head = self.extent(inode, 1)
        require(head[:4] == struct.pack('<I', 0x3bbe0ad9)
                and self.run(head, 4) == (inode, 1), 'BFS inode')
        require(struct.unpack_from('<I', head, 20)[0] & 0xf000 ==
                (0x4000 if directory else 0x8000), 'BFS inode type')
        length, = struct.unpack_from('<Q', head, 72+136)
        require(0 < length <= (16 << 20 if directory else 512 << 20), 'file size')
        result = bytearray()

        def append(buf, pos, level):
            at, count = self.run(buf, pos)
            if count == 0:
                return
            if level == 0:
                need = min(count, (length-len(result)+self.bs-1)//self.bs)
                result.extend(self.extent(at, need))
            else:
                for n in range(count):
                    block = self.extent(at+n, 1)
                    for i in range(0, self.bs, 8):
                        append(block, i, level-1)
                        if len(result) >= length:
                            return
        for offset, level in [(i*8, 0) for i in range(12)] + [(104, 1), (120, 2)]:
            if len(result) < length:
                append(head, 72+offset, level)
        require(len(result) >= length, 'short BFS stream')
        del result[length:]
        return result

    def directory(self, inode):
        data = self.stream(inode, True)
        magic, size, depth, kind, root = struct.unpack_from('<IIIIq', data)
        require(magic == 0x69f6c2e8 and 512 <= size <= 65536
                and not (size & (size-1)) and 0 < depth <= 32 and kind == 0, 'B+tree header')
        visited, result = set(), {}

        def visit(at, remaining):
            require(at not in visited and at >= size and at % size == 0
                    and at+size <= len(data) and remaining > 0, 'B+tree node')
            visited.add(at)
            node = data[at:at+size]
            overflow, count, total = struct.unpack_from('<qHH', node, 16)
            lens = (28+total+7) & ~7
            require(lens+10*count <= size, 'B+tree node length')
            prev = 0
            for i in range(count):
                end, = struct.unpack_from('<H', node, lens+2*i)
                block, = struct.unpack_from('<q', node, lens+2*count+8*i)
                require(prev < end <= total, 'B+tree key length')
                if overflow == -1:
                    key = node[28+prev:28+end].decode()
                    require(key not in result, 'duplicate BFS key')
                    result[key] = block
                else:
                    visit(block, remaining-1)
                prev = end
            require(prev == total, 'B+tree lengths')
            if overflow != -1:
                visit(overflow, remaining-1)
        visit(root, depth)
        return result


class Package:
    def __init__(self, data):
        hdr = struct.unpack_from('>4sHHQHHIQQIIIIQQQ', data)
        magic, start, version, size, minor, comp, block, packed, length = hdr[:9]
        attrs, toc, strings, number = hdr[9], *hdr[13:]
        require(magic == b'hpkg' and version == 2 and 80 <= start < size
                and len(data) == size == start+packed and comp in (0, 1, 2)
                and block == 65536 and 0 < length < 2**33, 'HPKG header')
        self.data, self.length, self.block, self.comp = data, length, block, comp
        count = (length+block-1)//block
        self.offsets = [start]
        if comp:
            end = size-2*(count-1)
            require(start < end <= size, 'HPKG chunk table')
            for (n,) in struct.iter_unpack('>H', data[end:]):
                self.offsets.append(self.offsets[-1]+n+1)
            require(0 < end-self.offsets[-1] <= length-(count-1)*block, 'HPKG last chunk')
            self.offsets.append(end)
        else:
            require(length == packed, 'HPKG raw size')
            self.offsets = list(range(start, size, block)) + [size]
        self.limit = length-attrs-toc
        require(0 < self.limit and 0 < strings <= toc <= 64 << 20, 'HPKG TOC')
        self.toc = self.read(self.limit, toc)
        pool = self.toc[:strings].split(b'\0')
        require(len(pool) == number+2 and pool[-2:] == [b'', b''], 'HPKG strings')
        self.strings = [v.decode() for v in pool[:-2]]
        self.pos, self.entries = strings, {}
        self.parse('', None, 0)
        require(self.pos == toc, 'trailing HPKG TOC')
        print('HPKG_VERSION=2.%d COMPRESSION=%d PATHS=%d' % (minor, comp, len(self.entries)))

    @lru_cache(maxsize=32)
    def chunk(self, i):
        a, b = self.offsets[i:i+2]
        n = min(self.block, self.length-i*self.block)
        require(0 < b-a <= n, 'HPKG chunk size')
        buf = bytes(self.data[a:b])
        if len(buf) != n:
            if self.comp == 1:
                buf = zlib.decompress(buf)
            else:
                dst = ctypes.create_string_buffer(n)
                require(decoder()(dst, n, buf, len(buf)) == n, 'HPKG zstd chunk')
                buf = dst.raw
        require(len(buf) == n, 'HPKG decoded size')
        return buf

    def read(self, at, n):
        require(0 <= at <= at+n <= self.length and n <= 64 << 20, 'HPKG member range')
        first, skip = divmod(at, self.block)
        end = (at+n+self.block-1)//self.block
        return b''.join(self.chunk(i) for i in range(first, end))[skip:skip+n]

    def take(self, n):
        p = self.pos
        self.pos += n
        require(self.pos <= len(self.toc), 'HPKG tag bounds')
        return self.toc[p:self.pos]

    def uint(self):
        result = 0
        for shift in range(0, 64, 7):
            x = self.take(1)[0]
            result |= (x & 127) << shift
            if x < 128:
                return result
        raise ValueError('HPKG integer overflow')

    def value(self, kind, enc):
        if kind in (1, 2):
            return int.from_bytes(self.take(1 << enc), 'big', signed=kind == 1)
        if kind == 3 and enc == 1:
            return self.strings[self.uint()]
        if kind == 3 and enc == 0:
            end = self.toc.index(b'\0', self.pos)
            return self.take(end-self.pos+1)[:-1].decode()
        require(kind == 4 and enc in (0, 1), 'HPKG value encoding')
        size = self.uint()
        if enc == 0:
            return self.take(size)
        at = self.uint()
        require(at+size <= self.limit, 'HPKG data reference')
        return at, size

    def parse(self, path, entry, depth):
        require(depth < 100, 'HPKG nesting')
        while True:
            tag = self.uint()-1
            if tag == -1:
                return
            require(tag < 8192, 'HPKG tag')
            key = tag & 127
            val = self.value((tag >> 7) & 7, tag >> 11)
            if key == 0:
                require(isinstance(val, str) and val not in ('', '.', '..') and '/' not in val
                        and (depth == 0 or entry is not None), 'HPKG name')
                member = posixpath.join(path, val)
                require(member not in self.entries, 'duplicate HPKG path')
                self.entries[member] = {}
                if tag & 1024:
                    self.parse(member, self.entries[member], depth+1)
            else:
                if entry is not None and key in (1, 2, 13, 14):
                    require(key not in entry, 'duplicate HPKG member attribute')
                    entry[key] = val
                if tag & 1024:
                    self.parse(path, None, depth+1)

    def file(self, name):
        entry = self.entries[name]
        require(entry.get(1, 0) == 0 and 14 not in entry, 'regular member '+name)
        val = entry[13]
        return val if isinstance(val, bytes) else self.read(*val)
