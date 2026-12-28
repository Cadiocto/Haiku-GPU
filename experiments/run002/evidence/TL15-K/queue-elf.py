#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read the inlined time test in the pinned MediaPlayer builds. Never run the ELF."""
import argparse
import hashlib
import itertools
from pathlib import Path
import re
import subprocess

H = 1 << 23
MAX = (1 << 63) - 1
MASK = (1 << 64) - 1
NAME = 'VideoConsumer::_QueueBuffer(BBuffer*, int)'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read(path):
    def output(*cmd):
        return subprocess.check_output([*cmd, path], text=True, env={'LC_ALL': 'C'})
    symbols = [s.split(maxsplit=3) for s in output('nm', '-SC', '--defined-only').splitlines()]
    (address, size, _, _), = [s for s in symbols if len(s)==4 and s[2]=='T' and s[3]==NAME]
    start, size = int(address, 16), int(size, 16)
    require(0 < size < 4096, 'unrecognized function size')
    lines = output('objdump', '-dC', '--no-show-raw-insn', '--start-address='+hex(start),
                   '--stop-address='+hex(start+size)).splitlines()
    rows = []
    for line in lines:
        match = re.fullmatch(r'\s*([0-9a-f]+):\s+(\S+)\s*(.*)', line)
        if match:
            rows.append((int(match[1], 16), match[2], match[3]))
    return rows


def extract(rows):
    # Check the precise compiler layout used here, including the input
    # register or stack location of each value before abstracting the calls.
    def call(target):
        index, = [i for i, (_, op, arg) in enumerate(rows)
                  if op=='call' and '<'+target+'@plt>' in arg]
        return index
    now = call('BTimeSource::Now()')
    sched = call('BMediaEventLooper::SchedulingLatency() const')
    event = call('BMediaEventLooper::EventLatency() const')
    ctor = call('media_timed_event::media_timed_event(long, int, void*, unsigned int)')
    add = call('BTimedEventQueue::AddEvent(media_timed_event const&)')
    require(sched < event < now < ctor < add, 'call order')
    def saved(a,b):
        slot, = [arg[5:] for _,op,arg in rows[a+1:b]
                 if op=='mov' and re.fullmatch(r'%rax,-0x[0-9a-f]+\(%rbp\)',arg)]
        return slot
    a, b = saved(sched,event), saved(event,now)
    require(a != b, 'overlapping latency storage')
    pts, = [arg.split(',')[1] for _,op,arg in rows[:sched]
            if op=='mov' and arg.startswith('0x18(%rax),')]
    require(pts in ('%r12','%r13','%r14','%r15','%rbx'), 'PTS not preserved')
    # All real-time branches in this block must target the shared false return.
    false, = [pc for i,(pc,op,arg) in enumerate(rows[:sched])
              if op=='xor' and arg=='%ebx,%ebx' and
              ('mov','%ebx,%eax') in [r[1:] for r in rows[i+1:i+5]]]
    ready, = [i for i,(_,op,arg) in enumerate(rows[now+1:ctor],now+1)
              if op=='mov' and arg==pts+',%rsi']
    block = []
    for pc,op,arg in rows[now+1:ready]:
        if op in ('nopl','nop','nopw') or (op=='xchg' and arg=='%ax,%ax'):
            continue
        if op.startswith('j'):
            require(int(arg.split()[0],16)==false, 'unexpected jump target')
            require(op in ('js','jg','jge','ja','jae'), ('unsupported condition',op))
            block.append((op,'',''))
            continue
        if op=='lea' and arg=='-0xc0(%rbp),%r13':  # local event object
            require([row[1:] for row in rows[ready-2:ctor]] ==
                    [('mov','%r12,%rcx'),('mov','$0x6,%edx'),('mov',pts+',%rsi'),
                     ('mov','%r13,%rdi'),('mov','$0x1,%r8d')], 'event construction')
            break
        require(op in ('mov','movabs','lea','sub','or','cmp','add'), (hex(pc),op,arg))
        src, dst = arg.rsplit(',',1)
        if src.startswith('$'):
            src = int(src[1:],0)
        elif op=='lea':
            m=re.fullmatch(r'(0x[0-9a-f]+)?\((%\w+)(?:,(%\w+),1)?\)',src)
            require(m, ('unexpected lea',src))
            src=(int(m[1] or '0',0),m[2],m[3])
        block.append((op,src,dst))
    require(block and block[-1][0].startswith('j'),'incomplete decision')
    return (pts,a,b),block


def evaluate(inputs,block,at,now,event,scheduling):
    pts,a,b=inputs
    r={pts:at&MASK, '%rax':now&MASK, a:scheduling&MASK, b:event&MASK}
    condition={}
    for op,src,dst in block:
        if op.startswith('j'):
            if condition[op]:
                return None
            continue
        if op=='lea':
            disp,x,y=src
            r[dst]=(disp+r[x]+(r[y] if y else 0))&MASK
            continue
        value=src if isinstance(src,int) else r[src]
        if op in ('mov','movabs'):
            r[dst]=value
        elif op=='cmp':
            x,y=r[dst],value
            condition={'jg':(x^1<<63)>(y^1<<63),'jge':(x^1<<63)>=(y^1<<63),
                       'ja':x>y,'jae':x>=y}
        else:
            if op=='sub':
                r[dst]=(r[dst]-value)&MASK
            elif op=='add':
                r[dst]=(r[dst]+value)&MASK
            else:
                r[dst]|=value
            condition={'js':r[dst]>MAX}
    return r[pts]


def check(path,old):
    inputs,block=extract(read(path))
    print('ELF SHA256',hashlib.sha256(path.read_bytes()).hexdigest())
    print('READ',NAME,'PTS, scheduling, event:',*inputs)
    print('BLOCK',block)
    edges=(-(1<<63),-1,0,1,500,8000,H-1,H,H+1,2*H,MAX-H,MAX-1,MAX)
    wrong=0
    for args in itertools.product(edges,repeat=4):
        pts,now,ev,sch=args
        actual=evaluate(inputs,block,*args)
        wake=pts+ev+sch
        valid=min(args)>=0 and wake<MAX and -H<wake-now<H
        if actual!=(wake if valid else None):
            require(old and min(args)>=0 and actual==wake<MAX and wake-now<=-H,
                    ('unexpected queue decision',args,actual))
            wrong+=1
    require(wrong==(1620 if old else 0), 'incorrect stale count')
    print('STATIC queue decisions=28561 stale_admitted=%d expected_baseline=%s' % (wrong,old))
    if not old:
        # Perturb only the decoded decision. Include the strict lower and
        # upper endpoints and both adjacent legal events in every control.
        require(block[-3:]==[('add',H-1,'%rax'),('cmp',2*H-2,'%rax'),
                            ('ja','','')], 'unexpected horizon form')
        cases=[(3*H+d-8500,3*H,500,8000) for d in (-H,-H+1,H-1,H)]
        expected=[None,2*H+1,4*H-1,None]
        require([evaluate(inputs,block,*a) for a in cases]==expected,'strict endpoints')
        for index,change in [(-3,1),(-3,-1),(-2,1),(-2,-1),(-1,'jg'),(-1,'jae')]:
            trial=block.copy()
            op,value,dst=trial[index]
            trial[index]=(change,'','') if index==-1 else (op,value+change,dst)
            require([evaluate(inputs,trial,*a) for a in cases]!=expected,'undetected control')
        print('PASS 4 exact endpoint checks and 6 negative controls on decoded instructions')
    print('No target execution. Mode, ID and latency calls are preconditions here.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('player',type=Path)
    parser.add_argument('--baseline',action='store_true')
    opt=parser.parse_args()
    check(opt.player,opt.baseline)
