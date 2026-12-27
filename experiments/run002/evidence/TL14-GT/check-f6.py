#!/usr/bin/env python3
"""Linux host model only. Replace peripheral responses in a temporary flow.cpp."""
from pathlib import Path
import tempfile, subprocess, sys, os, re
if not __debug__ or len(sys.argv)!=2 or sys.argv[1] not in ('observe','strict'):
    raise SystemExit('python3 -B check-f6.py observe|strict in the project root')
here=Path('tests/run002-vtd-native')
src=(here/'flow.cpp').read_text()
def insert(old,new,replace=False):
    global src
    assert src.count(old)==1,old
    src=src.replace(old,new+'\n'+('' if replace else old))
insert('static unsigned resetRounds;', '''static unsigned variant;
static bool invalidResetStore;''')
insert('if (stuck) return;', '''if (variant==1 && resets==1) invalidResetStore=true;''')
insert('if (ok && resetRounds==1 && transition>=ResetWakeLost) {','''if (ok && resetRounds==1 && variant==1) {
                    reg(0x2203c)=1;
                }''')
insert('if (ok && resetRounds==1 && transition>=ResetWakeLost)', '''if (ok && resetRounds==1 && variant==2) reg(0xcec4)=1;''')
insert('if (transition==ResetMoved) reg(0x223a0)^=256;', '''if (variant==4) reg(0x223a0)=0;
            if (variant==5) reg(0x22080)=0;''')
insert('if (transition==StatusDrift) reg(0x22234)=1u<<30;', '''if (variant==6 || variant==21) reg(0x223a0)=0xf00f;
        if (variant==7) reg(0x223a0)=0xf00e;
        if (variant==3) reg(0xcec4)=1;
        if (variant==17) reg(0x223a0)=0xf00f,reg(0x22510)=1;''')
insert('printf("TL10_RETIRE head=', '''if (variant==8 || variant==9 || variant==15 || variant==16) {
        reg(0x22234)=(variant==9 ? 0x1c001u : 0x18001u);
    }
    if (variant==10) reg(0x22234)=0x18081;
    if (variant==11) reg(0x22234)=0x18009;
    if (variant==12) reg(0xcec4)=1;
    if (variant==22) reg(0xcec4)=0xfffffffeu;
    if (variant==23) reg(0xcec4)=0xffffffffu;
    if (variant==24) reg(0x22234)=0x14001;
    if (variant==25) reg(0x22234)=0x14001, job.hwsp[kCsbTailOffset/4]=0;
    if (variant==26) reg(0x220b0)=1;
    if (variant==13) reg(0x223a0)=0x3002;
    if (variant==14 || variant==15) reg(0x223a0)=0x2002;
    if (variant==16) reg(0x223a0)=2;
    if (variant==18) reg(0x22234)=0x98001;
    if (variant==19) reg(0x22234)=0x18000;
    if (variant==20 || variant==21) reg(0x22234)=0x18001,reg(0x223a0)=0x2002;''')
insert('if (ringTest::transition==ringTest::CursorAtStop)', '''if (ringTest::variant==20) reg(0x223a0)=2;''')
insert('const bool revoked=transition==RevokeStop || transition==RevokeClock;',r'''if (getenv("AUDIT_RUN")) {
            printf("EDGE var=%u rounds=%u bad_gdrst=%u switches=%u stores=%u loads=%u pair=%u/%u verified=%u returned=%u held=%u outcome=%u\n",
                variant,resetRounds,unsigned(invalidResetStore),switchWrites,words,loads,copies,fills,
                ledger.verified,ggttClear,unsigned(!f.released),ledger.outcome);
            assert(loads<=1 && publications<=loads);
            if (ledger.outcome==N150_HARDWARE_PASSED)
                assert(ledger.verified==3 && ggttClear==7 && f.released && copies==1 && fills==1);
            if (ledger.outcome==N150_QUARANTINED) assert(!f.released && f.dataLive && f.slLive);
            panelClose(ledger.outcome==N150_QUARANTINED);
            return true;
        }''')
insert('if (getenv("TL14_OWNER107")) {','''if(getenv("AUDIT_RUN")){
            owner107=true;entryCursor=0x7007;
            for(variant=0;variant<=26;variant++) one(LegacyValid,SwitchNormal,nullptr,0);
            return 0;
        }''')
run=(here/'check.sh').read_text().split('unset TL13_OWNER105')[0]
assert run.count('"$h/flow.cpp"')==1
run=run.replace('"$h/flow.cpp"','"$AUX/edge.cpp"').replace(' -O2 ',' -O0 ')
run+='build_flow production\nAUDIT_RUN=1 TL13_OWNER105=1 "$tmp/flow" >"$AUX/edge.log"\n'
labels='control reset_ring reset_gt switch_gt reset_csb0 reset_hws0 mode_f00f mode_f00e el_18001 el_1c001 el_active el_valid gt_fault bad_x x2 el_x2 el_x0 mode_sq_valid wait_sem no_invalid x_drift combined gt_no_valid gt_unreadable el_14001 el_missing eir'.split()
with tempfile.TemporaryDirectory() as t:
    temp=Path(t)
    (temp/'edge.cpp').write_text(src)
    proc=subprocess.run(['bash','-c',run],env=dict(os.environ,AUX=t))
    log=temp/'edge.log'
    if proc.returncode:
        if log.exists(): print(log.read_text()[-2000:])
        raise SystemExit(proc.returncode)
    records=log.read_text().split('TL13_CASE ')[1:]
    assert len(records)==len(labels)
    for i,rec in enumerate(records):
        line,=[l for l in rec.splitlines() if l.startswith('EDGE ')]
        fields={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
        state=re.search('candidate_execution=(\\w+)',rec)[1]
        print(labels[i],line,state,flush=True)
        assert i==fields['var']
        if i in (0,8,9,22): assert state=='HARDWARE_PASSED'
        if i in (1,7,10,11,13,17,18,19,20,25,26): assert state!='HARDWARE_PASSED'
        if i==1: assert fields['rounds']==1 and not fields['loads']
        if sys.argv[1]=='strict' and i in (2,3,12,23):
            assert state!='HARDWARE_PASSED',labels[i]
            if i in (2,3): assert not fields['loads'] and not fields['stores']
            if i==2: assert fields['rounds']==1
            if i in (12,23): assert fields['held'] and fields['loads']==1
    print('Host-only edge cases observed',len(labels),sys.argv[1])
