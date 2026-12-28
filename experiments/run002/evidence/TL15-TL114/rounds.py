#!/usr/bin/env python3
"""Offline Linux test. Only the simulated engine's reset replies vary.
Run from a clean Live 114 checkout. No device or guest execution."""
import os,pathlib,subprocess,tempfile,sys
P=pathlib.Path
if not __debug__: raise SystemExit('enable assertions')
assert subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()=='1c27f76876d6bebe95b9ebdfbf89f17232224695'
h=P('tests/run002-vtd-native')
src=(h/'flow.cpp').read_text()
def once(a,b):
    global src
    assert src.count(a)==1,a
    src=src.replace(a,b)
once("static unsigned resetRounds;", """static unsigned resetRounds;
static unsigned init114,first114,second114,requests114,clears114;""")
once("if (ringTest::legacy()) reg(0x2229c)=0;", """if (ringTest::legacy()) reg(0x2229c)=0;
    reg(0x220d0)=ringTest::init114;""")
once("if (reg(0x220d0)==0x10001) {","if (reg(0x220d0)==0x10001) { ++requests114;")
once("if (reg(0x220d0)==0x10000) {","if (reg(0x220d0)==0x10000) { ++clears114;")
a=src.index('assert(reg(0x220d0)==3 || (owner107 && resets==1 &&')
once(src[a:src.index('if (stuck) return;',a)],'''assert(reg(0x220d0)==(resets ? first114 : init114==2 ? 2u:3u));
            ''')
needle='if (owner107 && trial==LegacyCleared) reg(0x223a0)=0;'
once(needle, '''reg(0x220d0)=resets==1 ? first114 : second114;
            '''+needle)
needle='const bool revoked=transition==RevokeStop || transition==RevokeClock;'
once(needle, r'''if (getenv("ROUND114")) {
            printf("ROUND114 trial=%u initial=%u first=%u second=%u set=%u clear=%u rounds=%u mode=%u words=%u loads=%u posted=%u submitted=%u verified=%u gtt=%u/%u released=%u data=%u tables=%u outcome=%u rc=%d\n",
                 unsigned(trial), init114, first114, second114, requests114, clears114, resetRounds, switchWrites, words, loads, publications, ledger.submitted, ledger.verified, ggttSet,ggttClear,unsigned(f.released),unsigned(f.dataLive),unsigned(f.slLive),ledger.outcome,rc);
            panelClose(ledger.outcome==N150_QUARANTINED);
            return true;
        }
        '''+needle)
needle='if (getenv("TL14_OWNER107")) {'
once(needle,'''if (getenv("ROUND114")) {
            owner107=true; entryCursor=0x7007;
            for (auto m:{LegacyValid,LegacyCleared,InitialStop,InitialStopCleared})
            for (auto pre:{0u,2u}) {
                init114=pre;
                for (auto first:{0u,2u,3u,1u,4u}) {
                    first114=first;
                    for (auto last:{0u,2u,3u,1u,4u}) {
                        second114=last;
                        one(m,SwitchNormal,nullptr,0);
                        if (first==1 || first==4 || (first==3 && pre==2)) break;
                    }
                }
            }
            return 0;
        }
        '''+needle)
with tempfile.TemporaryDirectory() as t:
    a=P(t)
    (a/'flow-extra.cpp').write_text(src)
    script=(h/'check.sh').read_text().split('unset TL13_OWNER105')[0]
    assert script.count('"$h/flow.cpp"')==1
    script=script.replace('"$h/flow.cpp"','"$AUX/flow-extra.cpp"')
    script+='build_flow production\nROUND114=1 TL13_OWNER105=1 "$tmp/flow" > "$AUX/cases.log"\n'
    env={k:v for k,v in os.environ.items() if not k.startswith('TL')}
    proc=subprocess.run(['bash','-c',script],env=dict(env,AUX=t))
    lines=(a/'cases.log').read_text().splitlines() if (a/'cases.log').exists() else []
    if proc.returncode:
        print(*lines[-12:],sep='\n',file=sys.stderr)
        raise SystemExit(proc.returncode)
    rows=[s for s in lines if s.startswith('ROUND114 ')]
seen=set()
ok=bad=0
for row in rows:
    print(row)
    v=dict(pair.split('=') for pair in row.split()[1:])
    trial,i,a,b=(int(v[k]) for k in ('trial','initial','first','second'))
    n=tuple(int(v[k]) for k in ('set','clear','rounds','mode','words','loads','posted','submitted','verified'))
    first=a in (0,2) or (i==0 and a==3)
    good=first and (b in (0,2) or (a==3 and b==3))
    key=(trial,i,a,b)
    assert key not in seen
    seen.add(key)
    if good:
        assert n==(int(i==0),int(b==3),2,1,4,1,1,3,3),row
        assert [v[k] for k in ('gtt','released','data','tables','outcome','rc')]==['7/7','1','0','0','3','0'],row
        ok+=1
    else:
        assert n==(int(i==0),0,2 if first else 1,0,0,0,0,0,0),row
        assert v['gtt']=='0/0' and v['outcome']=='5' and int(v['rc'])!=0,row
        bad+=1
assert (ok,bad)==(44,76),(ok,bad)
print('HOST ONLY. PASS 120 distinct cold-entry 0x7007 cases, 44 completed, 76 stopped before publication. No device execution.')
