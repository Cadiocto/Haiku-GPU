#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recover the actual boot application, check executable section and handoff."""
from pathlib import Path
import runpy
import struct
import sys
import zipfile

assert __debug__
check=runpy.run_path(str(Path(__file__).with_name('verify-live-extra.py')))
image=bytearray()
digest=check['loader_from_iso'](Path(sys.argv[1]), image=image)
with zipfile.ZipFile(sys.argv[2]) as z:
    receipt=z.read('BCS0-EFI-LOADER.txt').decode('ascii').splitlines()
    assert len(receipt)==2 and receipt[1].split('  ')[0]==digest
assert image[:2]==b'MZ'
pos=struct.unpack_from('<I',image,60)[0]
assert image[pos:pos+4]==b'PE\x00\x00'
machine,count,_,_,_,size,flags=struct.unpack_from('<HHIIIHH',image,pos+4)
assert machine==0x8664 and 0<count<100 and flags&2 and size>=70
opt=pos+24
assert struct.unpack_from('<H',image,opt)[0]==0x20b
entry=struct.unpack_from('<I',image,opt+16)[0]
assert struct.unpack_from('<H',image,opt+68)[0]==10
executable=handoff=0
for i in range(count):
    base=opt+size+i*40
    length,va,raw,off=struct.unpack_from('<IIII',image,base+8)
    f=struct.unpack_from('<I',image,base+36)[0]
    assert off+raw<=len(image)
    if va<=entry<va+min(raw,length or raw) and f&0x20000000:
        executable+=1
    if f&0x40000000 and b'_boot_efi n150_gop_exit_v1\0' in image[off:off+min(raw,length or raw)]:
        handoff+=1
assert executable==1 and handoff>=1, (executable,handoff)
print('BOOTX64 PE32+ x86_64 subsystem EFI_APPLICATION, entry point and GOP handoff verified',len(image),digest)
