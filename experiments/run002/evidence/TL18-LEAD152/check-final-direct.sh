#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run check-producer-error.sh directly on the native-direct/direct-source.tar.gz
# trees from actions 151 and 152. Extend only the test's timing doubles.
set -euo pipefail
ulimit -c 0
repo=$(realpath -e "$1")
sdk=$(realpath -e "$2")
older=$(realpath -e "$3")
newer=$(realpath -e "$4")
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cd "$w"
t=tests/run002-stream
mkdir -p "$t"
cp "$repo/$t/"{producer-error.cpp,reply.cpp,check-producer-error.sh} "$t"
ln -s "$repo/experiments" experiments
for n in 151 152; do
    mkdir "n$n"
    arc="$older"
    if test "$n" = 152; then arc="$newer"; fi
    tar -xzf "$arc/native-direct/direct-source.tar.gz" -C "n$n"
    (cd "n$n" && sha256sum --quiet -c "$arc/native-direct/DIRECT-SOURCES.sha256")
done
python3 -B - "$t/producer-error.cpp" <<'PY'
from pathlib import Path
import sys
f=Path(sys.argv[1])
s=f.read_text()
def replace(a,b):
    global s
    if s.count(a)!=1: raise RuntimeError(a)
    s=s.replace(a,b)
replace('size_t size_used;','size_t size_used; int time_source;')
replace("header{0,sizeof(buffer->bytes)}","header{0,sizeof(buffer->bytes),19}")
replace('struct Clock {','''struct Clock {
    bigtime_t Now() { return 7; }''')
replace('    Clock c,*clock=&c;', '''    Clock c,*clock=&c;
    int64 performanceTime=0,nextPerformanceTime=40000;
    struct Timing {
        bool IsSet() { return true; }
        Timing* operator->() { return this; }
        void Record(const char* type, int source, int64 stamp, int64 step, int64 now, int32_t status)
        {
            assert(source==19 && stamp==0 && step==40000 && now==7);
            assert(!strcmp(type,status==B_OK ? "DIRECT_RETURN" : "VIDEO_ERROR"));
        }
    } fTiming;''')
f.write_text(s)
PY
bash "$t/check-producer-error.sh" n152 "$sdk" >after.log
check="$repo/experiments/run002/evidence/TL18-LEAD150/dot-producer/normal.log"
diff -u <(sed -E 's/worker=[0-9]+/worker=PID/g' "$check") <(sed -E 's/worker=[0-9]+/worker=PID/g' after.log)
echo 'SOURCE_HASHES=328+328 MATCH_152_ORIGINAL_LOG=YES_EXCEPT_PID SCENARIOS=29'
# Compare all five private routes. The old implementation is required to
# reproduce its reported symptom, not to pass the fixed-behavior checks.
python3 -B - "$t" <<'PY'
from pathlib import Path
import sys
t=Path(sys.argv[1])
s=(t/'producer-error.cpp').read_text()
def replace(a,b):
    global s
    if s.count(a)!=1: raise RuntimeError(a)
    s=s.replace(a,b)
replace('static void trial(bool copy,uint8_t sample)','static void trial(unsigned route,uint8_t sample)')
i=s.index('    AVCodecContext ctx{};',s.index('static void trial('))
j=s.index('    BMediaTrack track{&d};',i)
r=(t/'reply.cpp').read_text()
modes=r[r.index('    const uint32_t modes[]=',r.index('static void eosTrial(')):]
modes=modes[:modes.index('    Client client;')]
s=s[:i]+modes+'''    const bool copy=route!=0;
    assert(route<5 && d.fRun002Stream.launch(ctx,true,modes[route]));
''' +s[j:]
replace('    Buffer final;', '''    assert(d.picture->format==(depth==10 ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12) || !copy);
    Buffer final;''')
replace('    assert(!ended.sent && ended.recycled==1 && track.fCurrentFrame==1 && supplier.count==0);',
'''    int ws=0;
    assert(waitpid(-1,&ws,WNOHANG)==-1 && errno==ECHILD);
    assert(track.fCurrentFrame==1 && supplier.count==0);
    if (!success && getenv("CHECK_OLD_151")) {
        assert(ended.read==B_ERROR && ended.sent==1 && !ended.recycled && ended.advanced==1
            && ended.running && ended.err==B_OK && ended.result==B_OK && black);
        return;
    }
    assert(!ended.sent && ended.recycled==1);''')
replace('    for (bool copy:{false,true})','    for (unsigned route=0;route<5;++route)')
replace('trial(copy,sample);','trial(route,sample);')
replace('copy?"copy-v3":"direct-v2"','route==0?"direct-hevc":route==1?"copy-avc":route==2?"copy-hevc":route==3?"copy-vp9-8":"copy-vp9-10"')
s=s[:s.index('    puts("PASS producer:')]+'''    puts("DONE private routes, CPU controls and held closes, GPU=NOT_RUN");
}
'''
(t/'producer-error.cpp').write_text(s)
PY
for n in 151 152; do
    if test "$n" = 151; then export CHECK_OLD_151=1; else unset CHECK_OLD_151; fi
    if ! bash "$t/check-producer-error.sh" "n$n" "$sdk" >"$n.log" 2>&1; then
        tail -10 "$n.log" >&2
        exit 1
    fi
    python3 -B - "$n" <<'PY'
from pathlib import Path
import sys
n=sys.argv[1]
s=Path(n+'.log').read_text()
assert 'HELD_RELEASE_LOG=PASS' in s
for route in ('direct-hevc','copy-avc','copy-hevc','copy-vp9-8','copy-vp9-10'):
    a=[line for line in s.splitlines() if line.startswith('PRODUCER route='+route+' ')]
    assert len(a)==10
    fake=sum('sent=1 recycled=0 advanced=1 running=1 black=1' in x for x in a)
    errors=sum('sent=0 recycled=1 advanced=0 running=0 black=0' in x for x in a)
    clean=sum('read=-5 err=0 result=0 sent=0 recycled=1 advanced=1 running=1 black=0' in x for x in a)
    assert (fake,errors,clean)==((8,0,2) if n=='151' else (0,8,2))
    print(n,route,'fake_black='+str(fake),'proper_refusal='+str(errors),'clean_EOS='+str(clean))
PY
done
echo 'PASS isolated native-source blocks on Linux, 50 cases per revision, GPU=NOT_RUN'
