#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extra measurements of a validated CPU/RAM run, no fictitious scanout events."""
import csv, json, statistics, math, sys, subprocess
from pathlib import Path
src=Path(sys.argv[1]).resolve()
subprocess.run([sys.executable,'-B',src.parent/'check-long.py',src],check=True,stdout=subprocess.DEVNULL)
with src.open(newline='') as f:
    rows=[{k:int(v) if k!='codec' else v for k,v in row.items()} for row in csv.DictReader(f)]

def stats(values):
    if not values:
        return None
    data=sorted(values)
    return dict(zip(('p50','p95','p99','max'), (data[math.ceil(q*len(data))-1] for q in (.50,.95,.99,1))))

def group(data):
    last=None
    run=0
    worst=0
    intervals=[]
    count=late=0
    lag=[]
    gap=[]
    elapsed=0
    previous=None
    for row in data:
        if previous is None or any(row[k]!=previous[k] for k in ('codec','round')):
            last=None
            run=0
        else:
            elapsed+=row['due_us']-previous['due_us']-row['pause_us']
        previous=row
        if row['pause_us']:
            last=None
        if row['shown_us']<0:
            run+=1
            worst=max(run,worst)
            late+=1
            continue
        if last:
            intervals.append(row['shown_us']-last['shown_us'])
            gap.append((row['shown_us']-last['shown_us'])-(row['due_us']-last['due_us']))
        lag.append(abs(row['shown_us']-row['due_us']+row['pts_us']-row['pcm_us']))
        last=row
        run=0
        count+=1
    assert count+late==len(data)
    cpu=sum(r['cpu_us'] for r in data)
    return dict(frames=len(data),shown_ram=count,late=late,late_pct=round(100*late/len(data),3),
       injected=sum(r['stall'] for r in data),consecutive_drops_max=worst,
       ram_interval_us=stats(intervals),delta_to_due_spacing_us=stats(gap),projected_av_abs_us=stats(lag),
       decode_convert_cpu_us=cpu,pts_window_without_pause_us=elapsed,
       decode_convert_cpu_per_100_pts_us=round(100*cpu/elapsed,3),
       decode_wall_us=stats([r['decode_us'] for r in data]),
       conversion_wall_us=stats([r['convert_us'] for r in data]))

result=dict(source='Linux CPU fixture, 1920x1080, PCM projected',panel='NOT_RUN',speaker='NOT_RUN',
   VCS='NOT_RUN',hardware_verdict='NOT_DETERMINED',all=group(rows),streams={})
for name in dict.fromkeys(r['codec'] for r in rows):
    part=[r for r in rows if r['codec']==name]
    result['streams'][name]={label:group([r for r in part if r['round']==i]) for i,label in
                            enumerate(('shared_with_pause','private_seek_injected','shared_replay'))}
print(json.dumps(result,indent=2))
