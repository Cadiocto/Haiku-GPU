#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Measure queue latency in host RAM. No device, display or target binary.
set -euo pipefail
export LC_ALL=C
unset PYTHONOPTIMIZE
base=8651ed25e5712256636a782c7545c795909b6afa
repo=$(realpath -e "${1:?repository}")
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
git -C "$repo" archive "$base" tests/run002-tiled/present.cpp tests/run002-mock experiments/run002 | tar xf - -C "$d"
cd "$d"
python3 -B - <<'PY'
from pathlib import Path
src=Path('tests/run002-tiled/present.cpp').read_text()
a=src.index('void timed(unsigned rotation)')
b=src.index('const auto over=',a)
assert src[a:b].count('frames=48;')==1
assert 'b.verify(rotation);' in src[a:b]
src=src[:a]+src[a:b].replace('frames=48;', 'frames=480;')+r'''
    for (unsigned j=0;j<frames;++j)
        printf("%u,%u,%s,%lld,%lld\n",rotation,j,j%4 ? "partial" : "full",
            (long long)wall[j],(long long)cpu[j]);
}
}
int main()
{
    puts("rotation,id,kind,wall_ns,work_cpu_ns");
    timed(90);
    timed(270);
}
'''
Path('latency.cpp').write_text(src)
PY
a=experiments/run002/app_server
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -pthread \
	-I"$a" -Itests/run002-mock -Iexperiments/run002 -Iexperiments/run002/render -Iexperiments/run002/kernel latency.cpp "$a"/{N150TiledRenderer,N150ScreenDamage}.cpp -o timing
./timing > raw.csv
python3 -B - <<'PY'
import csv,sys
rows=list(csv.DictReader(open('raw.csv')))
assert len(rows)==960
for angle in (90,270):
    series=[r for r in rows if int(r['rotation'])==angle]
    assert [int(r['id']) for r in series]==list(range(480))
    for k in ('all','full','partial'):
        active=[r for r in series if k=='all' or r['kind']==k]
        assert len(active)==dict(all=480,full=120,partial=360)[k]
        def q(name):
            vals=sorted(int(r[name]) for r in active)
            assert vals[0]>0
            return '/'.join(str(vals[(len(vals)*p+99)//100-1]//1000) for p in (50,95,99))
        over=sum(int(r['wall_ns'])>16667000 for r in active)
        print('HOST_RAM',angle,k,'exact',len(active),'us_p50/p95/p99',q('wall_ns'),
              'draw+publish_cpu_us',q('work_cpu_ns'),'over_16667us',over,file=sys.stderr)
PY
cat raw.csv
