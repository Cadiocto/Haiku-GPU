#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only synthetic host cases. This is not a classifier for owner data."""
import csv
from collections import Counter
import itertools
import re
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
               'outcome','submitted','verified','dma','picture','gt','ctl','gt_case','released','model_pte_writes')
    trace = ('raw','seed','bind','load','done','tail','stop','exit','mask')
    out = csv.DictWriter(sys.stdout, fieldnames=columns+('reset',)+trace, lineterminator='\n')
    out.writeheader()
    sid = 'n150_sid=0102030405060708090a0b0c0d0e0f10 n150_'
    stats = Counter()
    gt_cases = set()
    stage_by_case = dict(control=18, prior=1, unavailable_entry=1, no_valid=18,
        between_resets=5, mode=7, first_word=10, descriptor=10, before_load=11,
        pulse=11, after_load=12, unavailable_after=12, stop=14, return3=16,
        return7=16, bad_copy=18, bad_fill=18, cancel=18, resumed=17, cache=18,
        power=18, pre_bind=9, post_resume=9)
    fixture='0123456789abcdef0123456789abcdef01234567'
    ok = set()
    guards = set()
    adopted = set()
    count, = [int(x.split()[2]) for x in (folder/'TL14').read_text().splitlines()
              if x.startswith('PASS TL14 ') and x.endswith(' owner107 and control sessions')]
    require(count >= 70, ('owner107 coverage', count))
    for model,n in (('POSITIVE',44),('COLD',5),('CLOCK',2),('WAIT',45),('TL14',count),('GT',23)):
        cases = (folder/model).read_text().split('TL13_CASE ')[1:]
        require(len(cases)==n,(model,'count'))
        for block in cases:
            lines = block.splitlines()
            case = fields(lines[0])
            event = one(lines,sid+'submission ')
            final = one(lines,sid+'final ')
            io = one(lines,'submission_v1=valid ')
            origin = one(lines,sid+'origin ')
            producer = one(lines,'candidate_telemetry=')
            require(producer==dict(candidate_telemetry='15',build=fixture,sid=sid[9:41]), (case,producer))
            samples = [any(l.startswith(sid+t+' ') for l in lines) for t in ('cold','csb')]
            park=origin.pop('park')
            ctl=origin.pop('ctl')
            require(re.fullmatch(r'[0-7][0-9]{2}[a-f0-9]{8}',ctl), (case,ctl))
            gt=origin.pop('gt')
            require(re.fullmatch(r'[1-4][0-9]{2}[a-f0-9]{8}',gt), (case,gt))
            kind,stage,signal=int(gt[0]),int(gt[1:3]),int(gt[3:],16)
            want = 4 if signal==0xffffffff else 1 if not signal&1 else 2 if stage==1 else 3
            require(1<=stage<=18 and kind==want, (case,'GT kind',gt))
            require(samples != [False,True] and re.fullmatch('[a-f0-9]{20}',park)
                    and origin==dict(n150_sid=sid[9:41],tl='15',build=fixture,sample=str(sum(samples))), (case,origin))
            if samples[1]:
                require(re.fullmatch(r'1f[23][023].{16}',park) and int(park[8:16],16)&409==409, (case,park))
            if not any(samples):
                require(park=='0'*20, (case,park))
            hw = one(lines,sid+'platform_final ')
            cli = one(lines,'candidate_execution=')
            grant = one(lines,sid+'grant ')
            name = released = ''
            if model=='GT':
                marker = one(lines,'TL14_GT case=')
                name=marker['case']
                require(name in stage_by_case and name not in gt_cases, name)
                gt_cases.add(name)
                released=marker['released']
                require(gt[3:]==marker['signal'] and stage_by_case[name]==stage, (name,gt))
                allowed=name in ('control','no_valid')
                early=name in ('prior','unavailable_entry')
                data_failure=name in ('bad_copy','bad_fill','cancel')
                outcome='1' if early else '3' if allowed else '4' if data_failure else '5'
                require(marker['outcome']==final['outcome']==outcome and
                        cli['candidate_execution']=={'1':'BLOCKED','3':'HARDWARE_PASSED',
                             '4':'FAILED','5':'QUARANTINED'}[outcome],(name,final))
                require(released==str(int(outcome!='5')) and
                        marker['cleared']==str(int(name=='pulse')), (name,'release or pulse'))
                expect='3' if allowed or name in ('cache','power') else {
                    'bad_copy':'2','bad_fill':'1'}.get(name,'0')
                require(marker['verified']==final['verified']==expect, (name,'data'))
                loads='1' if stage>=12 and name!='cancel' else '0'
                # The independent fixture counts writes. The wire ledger
                # credits the entire set only after final PTE readback.
                if name in ('return3','return7'):
                    require(marker['pte']=='7/'+name[-1] and event['pte']=='7/0',name)
                else:
                    require(marker['pte']==event['pte'],name)
                require(marker['copy']==marker['fill']==marker['loads']==event['attempt']==loads
                        and marker['words']==event['words'],name)
                require((kind==1)==(allowed or data_failure), (name,'fault latch'))
            else:
                require(kind==1 and signal==0,(case,'unexpected source of GT error'))
            inherited=model=='TL14' and case['state'] in ('26','27')
            if inherited:
                require(ctl==('70200000008' if case['state']=='26' else '20100000004')
                        and cli['candidate_execution']=='BLOCKED' and not any(samples)
                        and event['attempt']=='0' and event['pte']=='0/0',case)
            if inherited or name in ('prior','unavailable_entry'):
                require(grant['inventory']==grant['eligible']==grant['pages']=='0'
                        and grant['allocation']=='none',name)
            else:
                require(grant['inventory']=='11776' and grant['eligible']==(
                    '138' if model in ('TL14','GT') else '136') and grant['pages']=='7'
                    and grant['v']=='4' and grant['allocation']=='issued',case)
            require(all(io[k]==v for k,v in event.items() if k!='n150_sid'),(case,'SID/CLI'))
            require(final['submitted']==cli['submitted_mask'] and final['verified']==cli['verified_mask'],case)
            row = dict(case,model=model,gt=gt,ctl=ctl,gt_case=name,released=released, outcome='model_'+cli['candidate_execution'],
                       submitted=final['submitted'], verified=final['verified'], dma=hw['dma'],picture=hw['picture'])
            row['model_pte_writes']=marker['pte'] if model=='GT' else ''
            row.update({k:event[k] for k in columns if k not in row})
            if model=='TL14' and not inherited:
                require(one(lines,sid+'windows ')['selected']=='30',case)
                cold = one(lines,sid+'cold ')
                row['reset'] = cold['reset']
                row['raw'] = str(int(cold['csb_lo']) | int(cold['csb_hi']) << 8)
                if cold.get('v')=='15':
                    data = one(lines,sid+'csb ')
                    require(data['raw']==row['raw'],case)
                    row.update({k:data[k] for k in trace})
                else:
                    require(not any(l.startswith(sid+'csb ') for l in lines),case)
            stats[model,row['outcome']]+=1
            if row['outcome']=='model_HARDWARE_PASSED':
                require(ctl[:3]=='118' and not (int(ctl[3:],16)&5) and kind==1 and stage==18 and row['mode'] in ('leg_ok0','leg_ok1') and row['stage']==row['reason']=='none'
                        and row['submitted']==row['verified']=='3' and row['words']=='4' and row['pte']=='7/7'
                        and row['attempt']==row['posted']==row['retired']==row['picture']=='1'
                        and row['dma']=='RESTORED' and one(lines,sid+'proof ')['load']=='1'
                        and 'LOAD=1 Copy=1 Fill=1' in block,case)
                if model=='TL14':
                    done = int(row['done'])
                    require(row['reset']=='9' and done==(0x2002 if case['case']=='4' else 2)
                            and tuple(int(row[k]) for k in trace[1:])==
                            (0,0,0,done,2,done,0,0),case)
                    require(final['copy']==final['fill']=='8/0' and
                            one(lines,sid+'windows ')['reserve']=='released',case)
                    adopted.add((int(row['raw']),row['init_stop'],row['mode'][-1]))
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
    require(gt_cases==set(stage_by_case),gt_cases)
    require(adopted==set(itertools.product((0x7007,7,0x707),'01','01'))
            and stats['TL14','model_HARDWARE_PASSED']==12, adopted)
    require(ok==set(itertools.product('01',repeat=3)) and stats['POSITIVE','model_HARDWARE_PASSED']==8,ok)
    require(guards==set(itertools.product(('preempt','late_wait','late_owner','late_sq','late_pte',
                                          'late_neighbour','late_stop','late_wake','late_tes'),'01234')),guards)
    print('MODEL_ONLY',sum(stats.values()),'samples',len(ok),'STOP/CTL/EQ combinations',
          len(adopted),'TL14 CSB/STOP/CTL combinations',len(guards),'late controls',len(gt_cases),'GT cases, repeated cases across suites, NO TARGET EXECUTION',file=sys.stderr)

if __name__=='__main__':
    verify(Path(sys.argv[1]))
