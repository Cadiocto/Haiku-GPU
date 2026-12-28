#!/usr/bin/env python3
"""TL15: alter only the existing host model at its STOP hook. No target execution."""
import pathlib, subprocess, sys
p=pathlib.Path
h=p("tests/run002-vtd-native")
src=(h/'flow.cpp').read_text()
dst=p(__file__).resolve().parent
def add(old,new):
 global src
 assert src.count(old)==1,old
 src=src.replace(old,new)
add('static uint8_t* lateByte;', '''static uint8_t* lateByte;
static unsigned control=0;''')
add('memcpy(dst,src,bytes);','''if (ringTest::control>=41 && ringTest::control<=46) {
            const unsigned v=ringTest::control-41;
            ringTest::lateByte=(v<2 ? dst : v<4 ? color : const_cast<uint8_t*>(src))+(v%2 ? bytes/2 : 0);
        }
        memcpy(dst,src,bytes);''')
add('case CsbDrift: lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+kCsbRingOffset+16; break;', '''case CsbDrift:
            if (control==0) lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+kCsbRingOffset+16;
            else if (control<=24) lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+kCsbRingOffset+4*(control-1)+3;
            else if (control<=28) lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+kCsbTailOffset+(control-25);
            else if (control<=32) lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+0x100+(control-29);
            else if (control<=40) lateByte=reinterpret_cast<uint8_t*>(job.evidence)+(control-33);
            assert(lateByte);
            break;''')
add('if (getenv("TL14_GT")) {','''if (getenv("REVIEW_TL15")) {
            owner107=true;entryCursor=0x7007;
            for (auto v:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared})
                one(v,SwitchNormal,nullptr,0);
            for (control=1;control<=46;++control) one(CsbDrift,SwitchNormal,nullptr,0);
            assert(count==50);
            puts("PASS TL15 host model 4/4 normal + 46/46 post-STOP retention checks");
            return 0;
        }
        if (getenv("TL14_GT")) {''')
add('const bool exact=!memcmp(windows::initial,windows::image,sizeof windows::image);','''if (getenv("REVIEW_TL15")) {
            printf("END_CHECK test=%u control=%u rounds=%u words=%u loads=%u submitted=%u verified=%u stopped=%u changed=%u gtt=%u/%u release=%u data=%u sl=%u outcome=%u first=%u rc=%d\\n",
             unsigned(trial),control,resetRounds,words,loads,ledger.submitted,ledger.verified,
             unsigned(stopped),unsigned(changedAtStop),ggttSet,ggttClear,unsigned(f.released),unsigned(f.dataLive),unsigned(f.slLive),
             ledger.outcome,proof.firstFailure,rc);
            assert(resetRounds==2 && !detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
        }
        const bool exact=!memcmp(windows::initial,windows::image,sizeof windows::image);''')
(dst/'test.cpp').write_text(src)
cmd=(h/'check.sh').read_text().split('unset TL13_OWNER105')[0]
cmd=cmd.replace('"$h/flow.cpp"','"$ROOT/test.cpp"')
cmd+='\nbuild_flow production\nREVIEW_TL15=1 TL13_OWNER105=1 "$tmp/flow"\n'
with (dst/'results.log').open('w') as f:
 subprocess.run(['bash','-c','ROOT="$1"\n'+cmd,'replay',str(dst)],stdout=f,stderr=subprocess.STDOUT,check=True)
lines=(dst/'results.log').read_text().splitlines()
report=[l for l in lines if l.startswith('END_CHECK ') or l.startswith('PASS TL15 host model')]
assert len(report)==51 and report[-1].startswith('PASS TL15 host')
(dst/'summary.txt').write_text('\n'.join(report)+'\n')
print(report[-1])
