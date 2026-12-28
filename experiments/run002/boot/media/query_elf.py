#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extra static checks for the optional --query entry point. Never run guest code."""
import argparse
import mmap
from pathlib import Path
import tempfile

import private_va as va

REQUIRED = {
    va.CODEC: 'avcodec_version avcodec_get_hw_config avcodec_find_decoder_by_name',
    va.UTIL: 'avutil_version av_hwdevice_find_type_by_name av_get_pix_fmt',
    va.VA: ('vaGetDisplayRenkuN150 vaInitialize vaTerminate vaQueryVendorString '
            'vaMaxNumProfiles vaMaxNumEntrypoints vaQueryConfigProfiles vaQueryConfigEntrypoints '
            'vaGetConfigAttributes vaCreateConfig vaQuerySurfaceAttributes vaDestroyConfig')
}


def providers(tree):
    for name, symbols in REQUIRED.items():
        library = tree.images[va.BASE+name]
        symbols = symbols.split()
        va.require(not set(symbols)-library.exports, ('missing query exports', name, symbols))
        print('QUERY_EXPORTS='+name, *symbols)


def helper(binary):
    va.require(binary[:7] == b'\x7fELF\x02\x01\x01' and binary[16:20] == b'\x03\0>\0', 'target ABI')
    with tempfile.TemporaryDirectory() as work:
        image = va.closure.read_image(binary, va.LINK, Path(work)/'check.elf')
    va.require(image.soname == '_APP_' and not image.search and va.ROOT in image.needed
               and set(image.needed) <= {va.ROOT, va.GCC, va.CPP}, 'helper isolation')
    names = {s.split('@')[0] for s in image.imports}
    must = {'open', 'close', '__ioctl', 'dlopen', 'dlsym', 'dladdr', 'dlclose'}
    va.require(must <= names, ('helper missing imports', must-names))
    for label in ('--query', '/dev/misc/n150_render', 'N150_VA_QUERY=', 'N150_VA_PROFILE ',
                  'NO_MEDIA_OWNER', 'NO_CODECS', 'STALE_DEVICE', 'SUBMITTED=0 VCS=NOT_RUN'):
        va.require(label.encode() in binary, 'helper marker '+label)
    for symbol in ' '.join(REQUIRED.values()).split():
        va.require(symbol.encode()+b'\0' in binary, 'missing dlsym target '+symbol)
    for symbol in ('vaCreateSurfaces', 'vaCreateContext', 'vaBeginPicture', 'vaRenderPicture',
                   'vaEndPicture', 'avcodec_open2', 'avcodec_send_packet', 'n150_va_frame'):
        va.require(symbol not in names and symbol.encode()+b'\0' not in binary,
                   'unexpected picture entry point '+symbol)
    print('QUERY_ELF=PASS SHA256='+va.sha(binary)+' EXECUTED=0')


def from_iso(path):
    hits = []
    with path.open('rb') as handle, mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        bfs = va.BFS(raw)
        packages, _ = va.closure.inspect_bfs(bfs)
        for key, inode in packages.items():
            package = va.Package(bfs.stream(inode))
            name = va.BASE + va.LINK
            if name in package.entries:
                va.require(key.startswith('haiku-') and package.entries[name].get(1, 0) == 0,
                           'wrong link-check owner')
                hits.append(bytes(package.file(name)))
            package.chunk.cache_clear()
    va.require(len(hits) == 1, 'missing or duplicated helper')
    return hits[0]


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('components', type=Path)
    parser.add_argument('candidate')
    source = parser.add_mutually_exclusive_group()
    source.add_argument('--iso', type=Path)
    source.add_argument('--helper', type=Path)
    args = parser.parse_args()
    providers(va.inspect(args.components.resolve(), args.candidate)[1])
    if args.iso or args.helper:
        helper(from_iso(args.iso) if args.iso else va.regular(args.helper))
    else:
        print('QUERY_PROVIDERS=PASS HELPER_ELF=NOT_CHECKED')
