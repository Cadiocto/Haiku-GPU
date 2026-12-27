#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only synthetic host cases. This is not a classifier for owner data."""
import csv
from collections import Counter
import itertools
from pathlib import Path
import sys

def require(cond, detail):
    if not cond:
        raise ValueError(detail)

def fields(words):
    items = [w.split('=',1) for w in words.split() if '=' in w]
    result = dict(items)
    require(len(items)==len(result), 'repeated field')
    return result

def one(lines, mark):
    hit, = [l for l in lines if l.startswith(mark)]
    return fields(hit)

def verify(folder):
    columns = ('model', 'case', 'state', 'injection', 'word', 'mode', 'init_stop', 'stage',
               'reason','words','attempt','posted','retired','cancel','pte','binding',
               'outcome','submitted','verified','dma','picture')
    out = csv.DictWriter(sys.stdout, fieldnames=columns, lineterminator='\n')
    out.writeheader()
    sid = 'n150_sid=0102030405060708090a0b0c0d0e0f10 n150_'
    stats = Counter()
    ok = set()
    guards = set()
    for model,n in (('POSITIVE',44),('COLD',5),('CLOCK',2),('WAIT',45)):
        cases = (folder/model).read_text().split('TL13_CASE ')[1:]
        require(len(cases)==n,(model,'count'))
        for block in cases:
            lines = block.splitlines()
            case = fields(lines[0])
            event = one(lines,sid+'submission ')
            final = one(lines,sid+'final ')
            io = one(lines,'submission_v1=valid ')
            hw = one(lines,sid+'platform_final ')
            cli = one(lines,'candidate_execution=')
            grant = one(lines,sid+'grant ')
            require(grant['inventory']=='11776' and grant['eligible']=='136' and grant['pages']=='7'
                    and grant['v']=='4' and grant['allocation']=='issued',case)
            require(all(io[k]==v for k,v in event.items() if k!='n150_sid'),(case,'SID/CLI'))
            require(final['submitted']==cli['submitted_mask'] and final['verified']==cli['verified_mask'],case)
            row = dict(case,model=model, outcome='model_'+cli['candidate_execution'],
                       submitted=final['submitted'], verified=final['verified'], dma=hw['dma'],picture=hw['picture'])
            row.update({k:event[k] for k in columns if k not in row})
            stats[model,row['outcome']]+=1
            if row['outcome']=='model_HARDWARE_PASSED':
                require(row['mode'] in ('leg_ok0','leg_ok1') and row['stage']==row['reason']=='none'
                        and row['submitted']==row['verified']=='3' and row['words']=='4' and row['pte']=='7/7'
                        and row['attempt']==row['posted']==row['retired']==row['picture']=='1'
                        and row['dma']=='RESTORED' and one(lines,sid+'proof ')['load']=='1'
                        and 'LOAD=1 Copy=1 Fill=1' in block,case)
                if model=='POSITIVE':
                    ok.add((row['init_stop'],row['mode'][-1],row['state']))
            if model=='WAIT':
                guard=one(lines,'TL11_GUARD ')
                require(guard['wrote']==guard['loads']==row['attempt']==row['posted']==row['retired']=='0'
                        and guard['step']==guard['words']==row['words']==row['word']
                        and row['submitted']==row['verified']=='0' and row['pte']=='7/0'
                        and row['outcome']=='model_QUARANTINED' and row['mode']=='leg_exec',case)
                guards.add((row['injection'],row['word']))
            if model=='CLOCK':
                require(row['attempt']=='0' and row['pte']=='0/0' and row['dma']=='NOT_STARTED'
                        and (row['state'],row['mode'],row['reason']) in
                        {('11','legacy','owner'),('14','leg_init','queue')},case)
            out.writerow(row)
    require(ok==set(itertools.product('01',repeat=3)) and stats['POSITIVE','model_HARDWARE_PASSED']==8,ok)
    require(guards==set(itertools.product(('preempt','late_wait','late_owner','late_sq','late_pte',
                                          'late_neighbour','late_stop','late_wake','late_tes'),'01234')),guards)
    print('MODEL_ONLY',sum(stats.values()),'samples',len(ok),'STOP/CTL/EQ combinations',
          len(guards),'late controls; repeated cases across suites; NO TARGET EXECUTION',file=sys.stderr)

if __name__=='__main__':
    verify(Path(sys.argv[1]))
