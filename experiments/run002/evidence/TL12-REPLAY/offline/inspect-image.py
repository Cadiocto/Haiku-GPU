#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only the RenkuOS anyboot layout, without mounting BFS or running guest code.
Requires Python 3.11+ and zstandard for HPKG compression 2. Run verify-live.py first.
Format references at RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d:
BFS bfs.h, BPlusTree.h and package/hpkg HPKGDefsPrivate.h, PackageAttributes.h,
PackageFileHeapReader.cpp, PackageFileHeapAccessorBase.cpp and PackageReaderImpl.cpp.
"""
import argparse
import hashlib
import mmap
import posixpath
import re
import runpy
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from functools import lru_cache
from pathlib import Path

here = Path(__file__).parent
extra = runpy.run_path(str(here/'verify-live-extra.py'))
require = extra['require']
sha = extra['sha']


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

    def package(self, pattern=r'haiku-[a-zA-Z0-9._~+-]+\.hpkg'):
        node = self.root
        for key in ('system', 'packages'):
            node = self.directory(node)[key]
        entries = self.directory(node)
        matches = [k for k in entries if re.fullmatch(pattern, k)]
        require(len(matches) == 1, 'unique HPKG '+pattern+' '+str(matches))
        path = matches[0]
        data = self.stream(entries[path])
        print('BFS_HPKG=/system/packages/'+path, 'BYTES='+str(len(data)), 'SHA256='+sha(data))
        return data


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
                import zstandard
                buf = zstandard.ZstdDecompressor().decompress(buf, max_output_size=n)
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


def inspect(iso, z, source, keep=None):
    with iso.open('rb') as image:
        require(iso.is_file() and image.seek(0, 2) > 1024, 'ISO path')
        image.seek(0)
        digest = hashlib.file_digest(image, 'sha256').hexdigest()
        require(digest not in extra['OLD']
                and z.read(iso.name+'.sha256').decode().split()[0] == digest, 'ISO receipt')
        print('ISO_SHA256='+digest)
        with mmap.mmap(image.fileno(), 0, access=mmap.ACCESS_READ) as raw:
            bfs = BFS(raw)
            label = raw[bfs.base+512:bfs.base+544].split(b'\0')[0]
            require(label == b'N150CandidateLab', 'candidate volume label')
            node = bfs.root
            for key in ('home', 'config', 'settings', 'boot', 'UserBootscript'):
                node = bfs.directory(node)[key]
            script = bytes(bfs.stream(node))
            marker = b'# CP37D_BCS0_CAPTURE_BEGIN'
            require(script.count(marker) == 1 and script.count(b'# CP37D_BCS0_CAPTURE_END') == 1,
                    'capture uniqueness')
            capture = script[script.index(marker):]
            require(sha(capture) == '3b8df8a609b2a1b5b5231f5efb3f5da84a6668f73030d3ddf8749c2b3a412aa9', 'live-capture-bcs0.sh hash')
            print('ISO_VOLUME=N150CandidateLab USER_BOOTSCRIPT_SHA256='+sha(script))
            print('CAPTURE_SOURCE_SHA256='+sha(capture))
            require(capture.count(b'/system/bin/n150-candidate-report >>') == 1
                    and capture.count(b'/system/bin/n150-report >>') == 1
                    and all(capture.count(b'RENKU-N150-'+stage+b'.txt') == 1
                            for stage in (b'EARLY', b'RUN002', b'ROUTE'))
                    and b'renku_route_4' in capture and b'submission_v1=' in capture
                    and b'n150_submission' in capture and b'legacy_unsupported' in capture
                    and b'n150_prepare_summary' in capture and b'n150_windows_summary' in capture
                    and b'n150_scan4_summary' in capture and b'n150_snapshot' in capture and b'n150_grant_summary' in capture
                    and b'n150_sid=$session ' in capture and b'candidate_session_v1=' in capture
                    and b'n150_trace_summary timing' in capture and b'n150_trace_summary capture' in capture
                    and b'n150_proof ' in capture and b'proof load=1 restored=7 index=' in capture
                    and b'n150_success_proof || return 1' in capture
                    and b'capture_stage=final early=' in capture, 'TL12 report hooks')
            subprocess.run(['bash','-n'], check=True, input=capture)
            hpkg = Package(bfs.package())
            core = Package(bfs.package(r'coreutils-[0-9][a-zA-Z0-9._~+-]*\.hpkg'))
            shell = Package(bfs.package(r'bash-[0-9][a-zA-Z0-9._~+-]*\.hpkg'))
            for pkg, command in ((hpkg, 'finddir'),(hpkg, 'listimage'),(hpkg, 'n150-report'),
                                 (hpkg,'n150-candidate-report'),(core,'sleep'),(core,'mv'),(shell,'bash')):
                name='bin/'+command
                meta=pkg.entries[name]
                mode=meta.get(2, 0)
                data=pkg.file(name)
                require(mode & 0o111, 'not executable '+name)
                extra['check_elf'](data, (), name)
                print('CAPTURE_DEPENDENCY='+name+' mode='+oct(mode)+' SHA256='+sha(data))
            require(capture == (source/'experiments/run002/kernel/live-capture-bcs0.sh').read_bytes(),
                    'capture source bytes')
            print('ISO_TL12_CAPTURE_HOOK=PASS')
    launch = hpkg.file('data/user_launch/user')
    require(launch.count(b'job user-bootscript') == launch.count(b'UserBootscript') == 1
            and re.search(rb'job user-bootscript\s*\{\s*launch /bin/sh ~/config/settings/boot/'
                          rb'UserBootscript\s+on initial_volumes_mounted\s*\}', launch),
            'UserBootscript launch hook')
    print('USER_LAUNCH_HOOK=initial_volumes_mounted')
    paths = [p.rstrip('/') for p in extra['lines'](z, 'package-static/HPKG-PATHS.txt')]
    require(sorted(paths) == sorted(hpkg.entries), 'package list differs from runner inventory')
    require(not any(p.startswith('add-ons/kernel/busses/agp_gart/') for p in paths),
            'foreign GART backend')
    manager=hpkg.file('add-ons/kernel/bus_managers/agp_gart')
    extra['check_elf'](manager, (), 'AGP manager')
    print('AGP_MANAGER_SHA256='+sha(manager)+' INTEL_GART_BACKEND=ABSENT')
    alias = extra['DRIVERS']+'dev/graphics/'+extra['DRIVER']
    driver = extra['DRIVERS']+'bin/'+extra['DRIVER']
    link = hpkg.entries[alias]
    require(link.get(1) == 2 and 13 not in link and not link[14].startswith('/')
            and posixpath.normpath(posixpath.join(posixpath.dirname(alias), link[14])) == driver,
            'unexpected Intel alias')
    require({p for p in paths if posixpath.basename(p) == 'intel_extreme'
             or (p.startswith(extra['DRIVERS']) and posixpath.basename(p).startswith('intel_extreme'))}
            == {alias, driver}, 'multiple Intel owners')
    print('EXCLUSIVE_DRIVER_ALIAS='+alias+' -> '+link[14])
    kernel = hpkg.file('kernel_x86_64')
    with tempfile.TemporaryDirectory() as work:
        k = Path(work)/'kernel_x86_64'
        m = Path(work)/'KERNEL-SHA256'
        k.write_bytes(kernel)
        m.write_bytes(z.read('native/KERNEL-SHA256'))
        check = runpy.run_path(str(here/'check-gop-kernel.py'))
        print('ISO_KERNEL_SHA256='+check['verify'](k, m))
        print('ISO_KERNEL_GOP_PT_LOAD_MARKERS='+str(len(check['MARKERS'])))
        symbols = subprocess.check_output(['nm', '-C', '--defined-only', k], text=True)
        require('n150_gate::permitGgtt(' not in symbols, 'legacy permit in kernel')
        for name in ('n150_gate::sService', 'n150_gate::sGgttService', 'n150_gate::state',
                     'n150_gate::bindGgtt', 'n150_gate::allocateGgtt', 'n150_gate::mapGgtt',
                     'n150_gate::attachGgtt', 'n150_gate::detachGgtt', 'n150_gate::controlGgtt',
                     'n150_gate::takeoverGgtt', 'n150_gate::mapGgttPage', 'n150_gate::acquire',
                     'n150_gate::mapConsole', 'n150_gate::confirm', 'n150_gate::finish',
                     'frame_buffer_console_init_post_vm', 'frame_buffer_console_init_post_modules'):
            matches = [s for s in symbols.splitlines() if s.split(' ', 2)[-1].split('(')[0] == name]
            require(len(matches) == 1, 'unique kernel definition '+name)
            print('KERNEL_DEFINITION='+name)
        for member in extra['TARGETS']:
            dst = Path(work)/posixpath.basename(member)
            require(not dst.exists(), 'duplicate ELF basename '+member)
            with dst.open('xb') as out:
                out.write(hpkg.file(member))
        if keep is not None:
            import shutil
            shutil.copytree(work,keep)
        runpy.run_path(str(here/'boot-edges.py'))['verify'](Path(work))
        subprocess.run([sys.executable, '-B', here/'test-boot-edges.py', work], check=True)
    server = hpkg.file('servers/app_server')
    extra['check_elf'](server, (), 'app_server')
    print('APP_SERVER_SHA256='+sha(server))
    for member, markers in extra['TARGETS'].items():
        name = posixpath.basename(member)
        data = hpkg.file(member)
        require(data == z.read('native/'+name), 'ISO bytes differ for '+name)
        extra['check_elf'](data, markers, name)
        if name in extra['RC2']:
            require(sha(data) == extra['RC2'][name], 'accelerant differs from RC2')
        print('ISO_NATIVE_MATCH='+sha(data)+'  '+member)
    # Also scan the entire decoded package data for a second exact copy.
    # A TOC match by itself would miss a duplicate under a different name.
    # Keep one overlap per scan, bounded by the largest target. Each match
    # is counted only in the chunk that contains its final byte.
    needles = {n: hpkg.file(n) for n in ('kernel_x86_64', *extra['TARGETS'])}
    require(all(needles.values()), 'empty native target')
    overlap = max(map(len, needles.values())) - 1
    found = {}
    tail = b''
    offset = 0
    for first in range(0, len(hpkg.offsets)-1, 64):
        block = tail + b''.join(hpkg.chunk(k) for k in range(first, min(first+64, len(hpkg.offsets)-1)))
        for name,value in needles.items():
            pos = block.find(value, max(0, len(tail) - len(value) + 1))
            if pos >= 0:
                require(name not in found and block.find(value, pos+1) == -1, 'unique heap contents '+name)
                found[name] = offset + pos - len(tail)
        offset += len(block)-len(tail)
        tail = block[-overlap:] if overlap else b''
    require(offset == hpkg.length, 'decoded heap length')
    for name,value in needles.items():
        require(name in found and hpkg.entries[name][13]==(found[name],len(value)), 'HPKG contents offset '+name)
        print('HPKG_UNIQUE_BYTES',name,found[name],len(value))
    print('IMAGE_REEXTRACTION=PASS REAL_REGISTRATION=NOT_TESTED')


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('iso', type=Path)
    args.add_argument('--source',required=True,type=Path)
    args.add_argument('--keep',type=Path)
    args.add_argument('evidence', type=Path)
    opt = args.parse_args()
    with zipfile.ZipFile(opt.evidence) as archive:
        inspect(opt.iso, archive, opt.source, opt.keep)
