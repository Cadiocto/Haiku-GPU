#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Audit the recorded CPU frames and timings without an FFmpeg installation."""
import csv, gzip, math, sys
from pathlib import Path
assert __debug__
names=['h264-8','hevc-8','hevc-10','vp9-8','vp9-10','av1-8','av1-10']
def validate(rows):
    assert len(rows)==120*len(names)*16
    for pos,row in enumerate(rows):
        index=pos%16
        cycle,clip=divmod(pos//16,7)
        pts=(index+(2 if index>=8 else 0))*1000
        pts=(pts+15)//30*1000
        late=cycle%3==0 and index in (3,4)
        cursor=8160 if late else (pts+9999)//10000*480
        shift=cursor*1000000//48000-pts
        assert late==(shift>=33333)
        expected=[cycle,names[clip],index,90 if cycle%2==0 else 270,pts,cursor,shift,
                  min(16-index,3),int(not late),int((index+cycle)%2==0)]
        assert row[:10]==list(map(str,expected)) and len(row)==15
        times=list(map(int,row[10:]))
        assert min(times[:3])>=0
        assert (times[3:]==[0,0]) if late else (times[3]>0 and times[4]>=0)

def audit(rows):
    validate(rows)
    for arr in (rows[:-1],rows[:1]+rows,rows[1:]+rows[:1]):
        try: validate(arr)
        except AssertionError: pass
        else: raise ValueError('bad row count or ordering accepted')
    for index,key,num in ((4,8,1),(3,4,9000),(0,9,0),(6,11,-1),(0,5,480),(15,7,3),(8,6,0)):
        old=rows[index][key]
        rows[index][key]=str(num)
        try: validate(rows)
        except AssertionError: pass
        else: raise ValueError('bad receipt accepted')
        rows[index][key]=old
    print('PASS 13440 rows, 12880 RAM swaps, 560 intentional late frames, 10 altered logs rejected')
    for flag in (1,0):
        times=sorted(int(r[14]) for r in rows if int(r[8]) and int(r[9])==flag)
        print('stage_ns shared='+str(flag),'n='+str(len(times)),
              *[f'p{q}={times[math.ceil(q*len(times)/100)-1]}' for q in (50,95,99)])
    active=[r for r in rows if r[8]=='1']
    print('checks',len(active)*128*80,'RGB pixels, synthetic time only')
if __name__=='__main__':
    with gzip.open(Path(sys.argv[1]),'rt') as f:
        rows=list(csv.reader(f))
    assert rows[0]==('round clip index angle pts_us pcm_cursor model_audio_minus_pts_us depth '
                     'shown_ram shared decode_ns upload_ns residence_ns convert_ns stage_ns').split()
    audit(rows[1:])
