#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the independent fine counters in captured server16 workloads.
Checks metadata and final XPIPE of each job. Does not publish or emulate retirement.
"""
from pathlib import Path
import sys

def need(ok):
    if not ok:
        raise ValueError('inconsistent workload')

def series(root, name):
    lines = (root/(name+'-state.txt')).read_text().splitlines()
    states = [x.split() for x in lines if x.startswith('CONTEXT ')]
    raw = (root/(name+'.txt')).read_text().splitlines()
    jobs = []
    for line in raw:
        words = line.split()
        if line.startswith('XREQ '):
            jobs.append((words,[],[]))
        elif line.startswith('XBO '):
            jobs[-1][1].append([int(k,0) for k in words[1:6]])
        elif line.startswith('XPIPE '):
            jobs[-1][2].append([int(k,0) for k in words[1:]])
    need(len(states)==len(jobs)==35)
    result = []
    for (_,ctx,slot,length,count,kind,address,value),(req,objects,pipes) in zip(states,jobs):
        address, value = int(address), int(value)
        need(kind=='fine' and req[1]==ctx and req[3]==length and int(count)==len(objects))
        need(slot==('compute' if (int(req[4],0)&63) else 'render'))
        need(pipes[-1][1:3]==[1,address] and pipes[-1][4:]==[value,0])
        matches=[(handle,va,size) for i,handle,size,va,flags in objects
                 if flags&4 and va<=address and address+8<=va+size]
        need(len(matches)==1)
        result.append((ctx,slot,address,matches[0],value))
    return result

def validate(jobs):
    last={}
    for ctx, slot, address, obj, value in jobs:
        key=ctx,slot
        if key not in last:
            need(all(address!=a and obj[0]!=o[0] for a,o,n in last.values()))
        old=last.get(key, (address,obj,0))
        need(old==(address,obj,value-1))
        last[key]=(address,obj,value)
    counters=tuple(last[key][2] for key in
                   (('2','render'),('2','compute'),('1','render'),('1','compute')))
    need(counters==(17,1,16,1))

for policy in sys.argv[2:]:
    negatives=0
    for workload in ('draw','texture'):
        for seed in (1,17):
            trace=series(Path(sys.argv[1]),f'server16-{policy}-{workload}-{seed}')
            validate(trace)
            for i in (4,5,6,34):
                ctx,slot,addr,bo,n=trace[i]
                for bad in ((ctx,slot,addr,bo,n-1), (ctx,slot,addr+8,bo,n),
                            (ctx,slot,addr,(bo[0]+300,*bo[1:]),n), (ctx,slot,addr,bo,i+1)):
                    try:
                        validate(trace[:i]+[bad]+trace[i+1:])
                    except ValueError:
                        negatives+=1
                    else:
                        raise ValueError('bad counter accepted')
    need(negatives==64)
    print(policy,'traces=4 requests=140 reader=17/1 writer=16/1 rejected=64 ANALYSIS_ONLY=1 GPU=NOT_RUN')
