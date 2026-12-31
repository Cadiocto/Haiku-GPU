#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Companion to check-iris-primary.py. Compare profile inputs, not GPU results."""
from pathlib import Path
import sys
import hashlib

folder=Path(sys.argv[1])
compare=sys.argv[2] if len(sys.argv)>2 else 'cold-renew'
if compare not in ('cold-renew','storage-renew'):
    raise ValueError('unknown comparison series')
def check(cond):
    if not cond:
        raise ValueError('inconsistent #41 capture')
def inspect(name):
    jobs=[]
    for line in (folder/(name+'.txt')).read_text().splitlines():
        p=line.split()
        if not p:
            continue
        if p[0]=='XREQ':
            jobs.append([])
        elif p[0]=='XBO':
            check(int(p[1])==len(jobs[-1]))
            jobs[-1].append(tuple(int(x,0) for x in p[2:6]))
    check(len(jobs)==35)
    frames=[]
    for i in range(16):
        w,r=jobs[2 if not i else 3+2*i],jobs[4+2*i]
        # Align the recorded handles, sizes, VA and write permissions.
        matches=[(a,b,h) for a,(h,n,v,f) in enumerate(w)
                 for b,(g,m,u,t) in enumerate(r)
                 if (h,n,v)==(g,m,u) and f&4 and not t&4]
        check(len(matches)==1)
        a,b,h=matches[0]
        frames.append((a,b,h,len(w)))
    segment=(folder/(name+'-state.txt')).read_text().split('CONTEXT ')[3]
    objects={}
    for line in segment.splitlines():
        p=line.split()
        if p[0]=='READ_ONLY':
            k=int(p[1])
            check(tuple(int(x,0) for x in p[2:6])==jobs[2][k])
            check(0<int(p[3])<=2<<20)
            data=bytearray(int(p[3]))
            objects[k]=(data,p[-1])
        elif p[0]=='LINE':
            off=int(p[1])
            row=bytes.fromhex(p[2])
            check(0<=off<=len(data)-64 and len(row)==64)
            data[off:off+64]=row
    for data,digest in objects.values():
        check(hashlib.sha256(data).hexdigest()==digest)
    return frames,{k:d for k,(d,_) in objects.items()},jobs[2]

for scene in ('draw','texture'):
    for seed in (1,17):
        first,other=[inspect(f'server16-{mode}-{scene}-{seed}')
                     for mode in ('uncompressed',compare)]
        left,right=first[1],other[1]
        check(left.keys()==right.keys())
        k=next(i for i in sorted(left) if left[i]!=right[i])
        off=next(i for i,(a,b) in enumerate(zip(left[k],right[k])) if a!=b)
        check(k==(5 if scene=='draw' else 6) and off==161)
        check(left[0]==right[0])
        target=7 if scene=='draw' else 5
        pointers=[int.from_bytes(b[k][160:168],'little') for b in (left,right)]
        check(pointers==[first[2][target][2],other[2][target][2]])
        print('target BO[%d] in RO[%d]+160'%(target,k),*(hex(val) for val in pointers))
        print(scene,seed,'writer3_same_batch=YES','first_RO_diff=BO[%u]+%u'%(k,off),
              f'byte={left[k][off]:02x}->{right[k][off]:02x}')
        for name,rows in zip(('uncompressed',compare),(first[0],other[0])):
            changes=[f'frame{i+1}:{row[0]}->{row[1]}@h{row[2]}({row[3]})'
                     for i,row in enumerate(rows) if not i or rows[i-1]!=row]
            print(' ',name,*changes)
print('SCOPE=RO_COMPARISON_AND_SURFACE_METADATA GPU=NOT_RUN')
