#!/usr/bin/env python3
"""Offline Q35 qtest harness: disposable RAM and EDU, no OS, disks or network."""
import os
import pathlib
import subprocess
import sys
import tempfile

qemu, binary = map(lambda arg: str(pathlib.Path(arg).resolve()), sys.argv[1:3])
with tempfile.TemporaryDirectory() as tmp:
    path = pathlib.Path(tmp)
    # Reset vector in a private test ROM: CLI; HLT; JMP HLT. No OS or
    # firmware services touch EDU/VT-d while QEMU's device clock advances.
    rom = bytearray([0xf4]) * 65536
    rom[0xfff0:0xfff4] = b'\xfa\xf4\xeb\xfd'
    bios = path/'empty-bios.bin'
    bios.write_bytes(rom)
    profiles = ['three', 'four'] if '--both' in sys.argv[3:] else ['three']
    for profile, mode in ((p, m) for p in profiles for m in ('restore', 'protection')):
        extra = ',aw-bits=48' if profile == 'four' else ''
        with (path/'qemu.log').open('w+') as log:
            vm = subprocess.Popen([qemu,'-machine','q35,accel=tcg','-device',
                'intel-iommu,intremap=off,caching-mode=on'+extra,'-device','edu,addr=03.0',
                '-bios',str(bios),'-m','128','-display','none','-nodefaults','-monitor',
                'none','-serial','none','-net','none','-qtest','stdio'],
                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log,
                text=True, bufsize=1)
            proc = subprocess.Popen([binary,mode,profile],stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,text=True,bufsize=1,env=os.environ)
            try:
                for command in proc.stdout:
                    vm.stdin.write(command)
                    reply = vm.stdout.readline()
                    if not reply: raise RuntimeError('qtest ended')
                    proc.stdin.write(reply)
                if proc.wait(timeout=10): raise RuntimeError('C++ VT-d harness failed')
            except Exception:
                log.seek(0)
                print(log.read()[-5000:],file=sys.stderr)
                raise
            finally:
                for process in (proc,vm):
                    if process.poll() is None: process.terminate()
                    process.wait(timeout=5)
