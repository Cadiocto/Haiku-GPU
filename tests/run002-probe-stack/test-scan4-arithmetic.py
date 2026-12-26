#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Independent scan arithmetic. No device input. Run from root of source checkout."""
from itertools import groupby
from pathlib import Path
import collections, random, runpy, subprocess

r = random.Random(70310)
k = Path('experiments/run002/kernel')
placement = runpy.run_path(str(k/'classify-candidate.py'))['_placement']
sh = (k/'live-capture-bcs0.sh').read_text()
sh = sh[sh.index('n150_grant_summary() {'):sh.index('n150_success_proof() (')]
cases, groups = [], collections.Counter()

def longest(group, accepted=None):
    return max((len(list(each)) for k, each in groupby(group) if accepted is None or k == accepted), default=0)

def next_row(way):
    if way == 0:
        return [r.choice((0,4,8)) if i % 4 != 3 else r.choice((1,2,3)) for i in range(512)]
    if way == 1:
        row = [r.choice((1,2,3)) for _ in range(512)]
        start, length = r.randrange(505), r.randrange(4,7)
        row[start:start+length] = [r.choice((0,4,8)) for _ in range(length)]
        row[-1] = r.choice((0,1,2,3,4))
        return row
    if way == 2:
        return [r.choice((1,2,3))]*512
    if way == 3:
        return [r.choice((0,4,8))]*512
    return [r.randrange(12) for _ in range(512)]

def single(mode, pages, pos):
    prior = [next_row(r.randrange(3)) for _ in range(pages)]
    if mode == 'refuse':
        row = next_row(r.randrange(3))
    elif mode in ('grant','late','lost'):
        row = next_row(r.choice((3,4)))
        row[:7] = [r.choice((0,4,8)) for _ in range(7)]
    else:
        row = next_row(r.randrange(5))[:pos]
    seen = sum(prior, []) + row
    zero = seen.count(0)
    present = sum(bool(x&1) for x in seen)
    flags = [[not x&3 for x in a[:511]] for a in prior+[row]]
    eligible = sum(map(sum,flags))
    avail = sum(flags[-1])
    span = longest(flags[-1], True)
    change, miss = int(mode=='change'), int(mode=='miss')
    n = len(seen) + change + miss
    assert n
    code = dict(grant='issued',late='budget',lost='lost',clock='budget',change='unstable',miss='unavailable',
                refuse='no_aux' if any(longest(a,True)>=4 for a in flags) else 'no_context')[mode]
    if (change or miss) and r.randrange(5)==0:
        code = r.choice(('budget','lost'))
    saved = 0
    if mode in ('grant','late','lost'):
        for i in range(r.randrange(8) if mode=='lost' else 7):
            saved += int(row[i]!=0)
    same = sum(x==y for x,y in zip(seen,seen[1:]))
    items = dict(z=zero,np=len(seen)-zero-present,p=present,guard=n//512,
                 deny=len(seen)-sum(map(len,[a[511:] for a in prior+[row]]))-eligible,
                 same=same,run=longest(seen),free=avail,span=span,saved=saved,change=change,miss=miss,
                 last=row.count(0),tail=int(len(row)==512 and row[-1]==0))
    grant = f'source=kernel allocation={code} inventory={n} eligible={eligible} pages={7 if code=="issued" else 0} ranges=0 v=4'
    scan = 'scan4 ' + ' '.join(f'{key}={value}' for key,value in items.items())
    placement('prepare reason=no_grant preflight=ggtt ggtt=not_run checked=0 zero=0 occupied=0 unstable=0 unavailable=0 longest=0 metadata=0',
              'windows allowed=0 tried=0 first=none selected=none skip=no_grant reserve=denied',
              'grant '+grant, [], dict(submitted_mask='0'), None, scan)
    groups[code] += 1
    cases.append(f"{grant}|n150_{scan}\n")

for _ in range(100):
    for mode in ('refuse','grant','late','lost','change','miss','clock'):
        position = r.choice((0,1,7,31,32,63,255,447,480,510,511))
        if mode == 'clock':
            position = r.randrange(16)*32
        single(mode, r.randrange(1 if not position else 0,7), position)
for mode in ('change','miss'):
    for idx in range(512):
        single(mode, 0, idx)
for idx in range(32,512,32):
    single('clock', 0, idx)
for mode in ('refuse','grant','late','lost'):
    single(mode, 502, 0)

sh += '''
set -f
tried=0
prepare='prepare reason=no_grant preflight=ggtt ggtt=not_run checked=0 zero=0 occupied=0 unstable=0 unavailable=0 longest=0 metadata=0'
selected=none
returned=nonzero
i=0
while IFS='|' read -r grant body; do
    i=$((i+1))
    n150_grant_summary "$grant" && n150_scan4_summary "$body" || { echo "failed $i $grant $body"; exit 1; }
done
echo "$i"
'''
for interpreter in ('/bin/sh','/bin/bash'):
    out = subprocess.run([interpreter,'-c',sh], input=''.join(cases),text=True,capture_output=True,timeout=60)
    assert not out.returncode and int(out.stdout) == len(cases), (out.stdout,out.stderr)
    print(interpreter, 'Python + sh accepted', len(cases), 'independent model scan aggregates', sorted(groups.items()))
