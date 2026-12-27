#!/usr/bin/env python3
"""Independent TL15 exercise of GDRST-only faults after submission preparation and RESET_CTL ownership. Run in repository root."""
import pathlib,subprocess,os,sys,sysconfig,tempfile
P=pathlib.Path
h=P('tests/run002-vtd-native'); out=P(__file__).resolve().parent
assert sys.argv[1] in ("v2","fixed")
src=(h/'flow.cpp').read_text()
def add(needle, text):
    global src
    assert src.count(needle) == 1, needle
    src = src.replace(needle,text+'\n'+needle)
add('static unsigned resetRounds;',r"""
struct RevCase { const char* label; unsigned point, reg, raw; };
static RevCase selected15{};
static unsigned sampled15=0, atWords15=0, atLoad15=0, atPte15=0, atCleared15=0, atCmd15=0;
""")
add('void modelPost()',r"""
static void inject15(unsigned where) {
    using namespace ringTest;
    if (selected15.point!=where || sampled15) return;
    if (where==1 || where==2) assert(reg(0x220d0)==3);
    else assert(resetRounds==2 && !reg(selected15.reg));
    atWords15=words; atLoad15=loads; atPte15=ggttSet; atCleared15=ggttClear;
    reg(selected15.reg)=selected15.raw;
    ++sampled15;
}
""")
anchor, = [x for x in ('if (reg(0x941c) && transition!=ResetForeign)', 'if (reg(0x941c) && transition!=ResetForeign && !ctl15::externalReset())') if x in src]
assert src.count(anchor) == 1
src=src.replace(anchor, anchor[:-1] + ' && !(ringTest::selected15.reg==0x941c && ringTest::sampled15))')
add('int64_t system_time() {', 'static void check15();')
add('guard11::tick();', 'check15();')
add('#include "tl14-gt.inc"',r'''
static void check15() {
    using namespace ringTest;
    const auto at=selected15.point;
    if (!at) return;
    if (at<=2) {
        if (resetRounds!=at || reg(0x941c) || sampled15>=2) return;
        if (!sampled15) inject15(at);
        else if (++sampled15==2) { assert(reg(0x220d0)==selected15.raw); reg(0x220d0)=3; }
        return;
    }
    if (sampled15) return;
    if (at==3) {
        if (!f.active || (reg(0x2209c)&0x100)) return;
        assert(ggttSet==0);
    } else if (at==9) {
        if (!reg(0x22550)) return;
        assert(reg(0x22550)==1 && words==4);
    } else if (at>=4 && at<=8) {
        if (!guard11::inside || guard11::port!=guard11::ports[at-4]) return;
        assert(ggttSet==7 && words==at-4 && !loads && !reg(0x22550));
    } else if (at==15) {
        if (ggttClear!=7 || f.dataLive || f.slLive || reg(0xa278)!=0x10000 || reg(0xd84) || reg(0x130044)!=1) return;
        static unsigned ticks;
        if (++ticks!=2) return;
    } else return;
    atCmd15=f.commands;
    inject15(at);
}
''')
add('gt14::change(gt14::AtStop);','inject15(10);')
add('if (ggttClear==3) gt14::change(gt14::Third);',r'''
        if (ggttClear==3) inject15(11);
        if (ggttClear==7) {
            inject15(12);
            if (!f.active && f.get<uint64_t>(32)==fw && ringTest::drains==3 && ringTest::contexts==3) {
                if (f.dataLive && !(reg(0x209c)&0x100)) inject15(13);
                if (!f.dataLive && (reg(0x209c)&0x100) && (reg(0x1c009c)&0x100)) inject15(14);
            }
        }
''')
add('case 31: assert(!f.active && f.slLive);', 'if (id==31 && ggttClear==7) inject15(16);')
src=src.replace('case 31: assert(!f.active && f.slLive);', 'case 31: assert(!f.active && f.slLive); if (ggttClear==7) inject15(16);').replace('if (id==31 && ggttClear==7) inject15(16);','')
add('const bool revoked=transition==RevokeStop || transition==RevokeClock;',r'''
        if (getenv("REVIEW_15")) {
            printf("REVIEW_15 %s point=%u reg=%08x val=%08x final=%08x sampled=%u at=%u/%u/%u/%u rounds=%u mode=%u words=%u loads=%u verified=%u pte=%u/%u released=%u data=%u sl=%u outcome=%u cmds=%u/%u\n",
                selected15.label,selected15.point,selected15.reg,selected15.raw,reg(selected15.reg),sampled15,atPte15,atWords15,atLoad15,atCleared15,
                resetRounds,switchWrites,words,loads,ledger.verified,ggttSet,ggttClear,
                unsigned(f.released),unsigned(f.dataLive),unsigned(f.slLive),ledger.outcome,atCmd15,f.commands);
            assert(bool(sampled15)==bool(selected15.point) && loads<=1 && publications<=loads);
            panelClose(ledger.outcome==N150_QUARANTINED);
            return true;
        }''')
add('if (getenv("TL14_OWNER107")) {','''
        if (getenv("REVIEW_15")) {
            owner107=true;entryCursor=0x7007;
            for (unsigned i=0;i<17;i++) {
                selected15={i==0?"normal":i<=2?"ready_lost":"foreign_gdrst",i,i<=2?0x220d0u:0x941cu,i<=2?1u:4u};
                one(LegacyValid,SwitchNormal,nullptr,0);
            }
            for (unsigned i=15;i<=16;i++) {
                selected15={"late_control",i,0x220d0u,4u};
                one(LegacyValid,SwitchNormal,nullptr,0);
            }
            return 0;
        }''')
run=(h/'check.sh').read_text().split('unset TL13_OWNER105')[0]
assert run.count('"$h/flow.cpp"')==1
run=run.replace('"$h/flow.cpp"','"$AUX/ind-flow.cpp"')
run+='build_flow production\nREVIEW_15=1 TL13_OWNER105=1 "$tmp/flow" >"$AUX/'+sys.argv[1]+'.log"\n'
(out/'ind-flow.cpp').write_text(src)
env={k:v for k,v in os.environ.items() if not k.startswith('TL')}
raise SystemExit(subprocess.run(['bash','-c',run],env=dict(env,AUX=str(out),TMPDIR=str(out))).returncode)
