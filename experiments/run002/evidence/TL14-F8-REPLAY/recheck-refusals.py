#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Revalidate F8 model transcripts using a checked out generation of the parser."""
import lzma, re, runpy
from pathlib import Path
if not __debug__:
    raise RuntimeError('Assertions required')
refusal=runpy.run_path('experiments/run002/kernel/classify-candidate.py')['kernel_refusal']
for key,expected,negative in [('capture',32,32),('late',624,616),('submit',812,800)]:
    path=Path(__file__).with_name('host-f8')/(key+'.log.xz')
    chunks=re.split(r'(?=^n150_sid=\S+ n150_final )',lzma.decompress(path.read_bytes()).decode(),flags=re.M)[1:]
    assert len(chunks)==expected
    count=0
    for block in chunks:
        raw=''.join(x for x in block.splitlines(True) if x.startswith('n150_sid='))
        try:
            refusal(raw,expected_build='0123456789abcdef0123456789abcdef01234567')
        except ValueError:
            assert 'n150_final outcome=3' in raw
        else:
            assert 'n150_final outcome=3' not in raw
            count+=1
    assert count==negative
    print(key,'refusals parsed',count,'model positives refused by kernel-only',len(chunks)-count)
