#!/usr/bin/env python3
"""Create a separate QA image by replacing both copies of the anyboot ESP."""
import os
import pathlib
import re
import shutil
import stat
import struct
import subprocess
import sys

source, fixture, output = map(pathlib.Path,sys.argv[1:4])
for path in (source,fixture):
    if not stat.S_ISREG(path.stat().st_mode): raise ValueError("input must be a regular file")
def esp(f):
    mbr=f.read(512)
    if mbr[510:] != b'\x55\xaa': raise ValueError("not a boot image")
    [(start,count)]=[struct.unpack_from('<II',mbr,pos+8) for pos in range(446,510,16) if mbr[pos+4]==0xef]
    if not start or not count or (start+count)*512>os.fstat(f.fileno()).st_size:
        raise ValueError("invalid ESP extent")
    return start*512,count*512
with source.open('rb') as image,fixture.open('rb') as f:
    at,count=esp(image)
    if fixture.stat().st_size==count: old,n=0,count
    else: old,n=esp(f)
    if count!=n: raise ValueError("ESP extents differ")
    f.seek(old)
    data=f.read(n)
    if len(data)!=n or data[510:512]!=b'\x55\xaa': raise ValueError("invalid fixture")
    toc=subprocess.check_output(['xorriso','-indev',str(source),'-report_el_torito','plain'],
        text=True,stderr=subprocess.DEVNULL)
    [(extent,lba)]=re.findall(r'^El Torito boot img\s*:\s+\d+\s+UEFI\s+y\s+none\s+\S+\s+\S+\s+(\d+)\s+(\d+)$',toc,re.M)
    embed=int(lba)*2048
    if int(extent)*512!=count or not 2048<=embed<at or embed+n>at:
        raise ValueError("invalid embedded ESP")
    image.seek(0)
    with output.open('xb') as out:
        shutil.copyfileobj(image,out,1024*1024)
        for offset in (embed,at):
            out.seek(offset);out.write(data)
