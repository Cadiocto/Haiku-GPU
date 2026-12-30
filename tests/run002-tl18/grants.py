# SPDX-License-Identifier: MIT
"""No code is executed from the synthetic ELF used in this package test."""
from pathlib import Path
import hashlib
import os
import runpy
import struct
import tempfile

root=Path(__file__).resolve().parents[2]
audit=runpy.run_path(str(root/'experiments/run002/boot/check-gop-kernel.py'))
markers=audit['MARKERS']
old=b'renku/n150/scanout-gate/v3\0'
current=old.replace(b'v3',b'v4')
rcs=b'renku/n150/rcs-grant/v1\0'
vcs=b'renku/n150/vcs-grant/v1\0'
base=b''.join(markers)
desktop=base.replace(old,current)+b'renku/n150/early-stop/v1\0N150_BEFORE_SHUTDOWN reboot='
with tempfile.TemporaryDirectory() as work:
    k=Path(work)/'kernel_x86_64'
    manifest=Path(work)/'KERNEL-SHA256'
    def check(profile,data,expected,tail=b''):
        os.environ['N150_CHECK_DESKTOP']=str(profile)
        elf=struct.pack('<16sHHIQQQIHHHHHH',b'\x7fELF\x02\x01\x01',2,62,1,
                        0x401000,64,0,0,64,56,1,0,0,0)
        elf+=struct.pack('<IIQQQQQQ',1,5,120,0x401000,0,len(data),len(data),1)+data+tail
        k.write_bytes(elf)
        digest=hashlib.sha256(elf).hexdigest()
        manifest.write_text(digest+'  kernel_x86_64\n')
        try:
            actual=audit['verify'](k,manifest)
        except ValueError:
            assert not expected
        else:
            assert expected and actual==digest
    check(0,base,True)
    check(1,desktop+rcs+vcs,True)
    check(1,desktop,False)
    check(1,base+rcs+vcs,False)
    check(0,desktop+rcs+vcs,False)
    check(1,desktop+rcs+vcs+old,False)
    for present,missing in ((rcs,vcs),(vcs,rcs)):
        check(0,base+present,False)
        check(1,desktop+present,False)
        check(1,desktop+present,False,missing)
print('PASS ELF gate membership, controls=2 negative=10, no kernel loaded')
