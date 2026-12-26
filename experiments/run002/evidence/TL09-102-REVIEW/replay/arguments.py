#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recheck the reviewed register transfers on the pinned Haiku x86-64 ELF.
The table specifies reviewed operands at executable, reachable PCs. A new
binary layout requires a fresh review. Mutations touch only decoded text.
"""
from pathlib import Path
import runpy,sys,hashlib,subprocess as sp,re
assert __debug__
here=Path(__file__).resolve().parent
link=runpy.run_path(str(here/'linkage.py'))
abi=runpy.run_path(str(here/'abi07.py'))
names={'launch':'(anonymous namespace)::launch()'}
for prefix, group in [('submit',abi['SUBMIT']),('poll',abi['POLL'])]:
    for level,name in zip(('owner','session','job'),group):names[level+'.'+prefix]=name
def inspect(path):
    m=link['Module'](path)
    text=sp.check_output(['objdump','-dwC','--no-show-raw-insn',str(path)],text=True)
    bypc={int(a,16):' '.join(b.split()) for a,b in re.findall(r'^\s*([0-9a-f]+):\s+(.+)$',text,re.M)}
    seen=set()
    table=[]
    for row in (here/'arguments.tsv').read_text().splitlines():
        if not row or row.startswith('#'):continue
        tag,role,pc,ins=row.split('\t')
        pc=int(pc,16)
        assert tag not in seen and pc not in [r[2] for r in table] and ins!='nop'
        seen.add(tag)
        assert pc in m.code[names[role]],(role,tag,hex(pc))
        m.data(pc,1,5)
        table.append((tag,role,pc,ins))
    def check(code):
        for tag,role,pc,ins in table:
            if code.get(pc)!=ins:raise ValueError((tag,role,hex(pc),ins,code.get(pc)))
    check(bypc)
    assert {r[1] for r in table}==set(names)
    assert {'floor','deadline','saveFloor','saveDeadline','pollAddress','pollEntry',
            'queueFloor','queueBusy','submitQueue','pollQueue','queueDeadline',
            'retryClock','retryLimit','pollCheck','timeOrigin','observer'} <= seen
    def route(source,destination,tail):
        hits=[pc for pc,target,_,is_tail,_ in m.funcs[names[source]]['calls']
              if target==names[destination] and bool(is_tail)==tail]
        assert len(hits)==1 and hits[0] in {v[2] for v in table if v[1]==source},(source,destination,hits)
    for k in ('submit','poll'):
        route('launch','owner.'+k,False)
        route('owner.'+k,'session.'+k,True)
        route('session.'+k,'job.'+k,False)
    for tag,role,pc,ins in table:
        previous=bypc[pc]
        bypc[pc]='nop'
        try:check(bypc)
        except ValueError as ex:assert ex.args[0][0]==tag
        else:raise ValueError('mutation accepted '+tag)
        finally:bypc[pc]=previous
        print(tag,role,hex(pc),ins)
    print('ELF_SHA256',hashlib.sha256(path.read_bytes()).hexdigest())
    print('TL08_ABI_ARGUMENTS=PASS REACHABLE_SITES=%d EDGES=6 NEGATIVE=%d STATIC_ONLY'%(len(table),len(table)))
if __name__=='__main__':link['verify_zip'](inspect,sys.argv[1])
