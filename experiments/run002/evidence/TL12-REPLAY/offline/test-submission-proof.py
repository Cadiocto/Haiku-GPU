#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Delete reachable instructions in private copies. Never invoke target code."""
import contextlib, io, re, runpy, subprocess, sys, tempfile
from pathlib import Path
check=runpy.run_path(str(Path(__file__).with_name('submission-proof.py')))
def verify(path):
    def inspect(p):
        with contextlib.redirect_stdout(io.StringIO()):
            return check['inspect'](p,fixture=sys.argv[1]=='--fixture')
    m,sites=inspect(path)
    text=subprocess.check_output(['objdump','-dw',path],text=True)
    words={int(a,16):bytes.fromhex(b) for a,b in re.findall(
        r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s',text,re.M)}
    with tempfile.TemporaryDirectory() as work:
        test=Path(work)/path.name
        for label,pc in sites.items():
            raw=words[pc]
            assert raw and raw==m.data(pc,len(raw),5)
            off,=[pos+pc-va for va,pos,n,f in m.loads
                    if f&5==5 and va<=pc and pc+len(raw)<=va+n]
            data=bytearray(m.raw)
            if label.endswith('_branch'):
                idx=off+(raw[0]==0x0f)
                assert data[idx] in (0x72,0x73,0x74,0x75,0x82,0x83,0x84,0x85)
                data[idx]^=1
            else:
                data[off:off+len(raw)]=b'\x90'*len(raw)
            assert len(data)==len(m.raw) and data!=m.raw
            test.write_bytes(data)
            try:inspect(test)
            except ValueError as ex:print('REJECT',label,hex(pc),str(ex)[:160])
            else:raise ValueError('mutation accepted '+label)
    assert len(sites)==len(set(sites.values()))==(33 if sys.argv[1]=='--fixture' else 40) and path.read_bytes()==m.raw
    print(f'TL12_PUBLICATION_ELF_NEGATIVE={len(sites)}/{len(sites)}')
if __name__=='__main__':
    if not __debug__: raise RuntimeError('Assertions required')
    if sys.argv[1]=='--fixture': verify(Path(sys.argv[2])/'n150_offscreen_review')
    else:check['api']['verify_zip'](verify,sys.argv[1])
