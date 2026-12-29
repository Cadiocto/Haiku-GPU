#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare the worker's actual publish times with the paced PCM and packet PTS."""
from pathlib import Path
import re
import sys


def rows(name):
    return [tuple(map(int, line.split(","))) for line in Path(name+".csv").read_text().splitlines()]


def quantile(values, percent):
    return sorted(values)[(len(values)*percent+99)//100-1]


seconds, rate = map(int, sys.argv[1:])
assert 4 <= seconds <= 60 and rate in (24, 30)
frames, samples = seconds*rate, 48000//rate
split, restart, continuous = 2*rate, rate+5, 3*rate
segments = ((0, rate), (rate, split), (restart, frames))
audio, video, decoded, published = (rows(k) for k in ("audio", "video", "decoded", "published"))
ref = Path("reference.raw").read_bytes()
assert len(ref) == frames*samples*4 and any(ref)
assert Path("rendered.raw").read_bytes() == b"".join(ref[a*samples*4:b*samples*4] for a, b in segments)
assert [n for n, pts in decoded] == [*range(split), *range(rate, frames)]
assert all(abs(pts*rate-n*1000000) <= 500*rate for n, pts in decoded)
assert [n for n, *_ in video] == [*range(split), *range(restart, frames)]
assert len(published) == sum(not drop for _, drop, _, _ in video)
assert all(row[1] > prev[1] for prev, row in zip(published, published[1:]))
assert any(drop for n, drop, *_ in video if rate//2 <= n < rate//2+4)
assert any(drop for n, drop, *_ in video if split+6 <= n < split+10)
a = v = p = 0
steady = []
origins, late, av, jitter = [], [], [], []
for first, end in segments:
    origin = audio[a][2] - first*1000000//rate
    origins.append(origin)
    head = a
    for sample in range(first*samples, end*samples, 480):
        at, block, due, sent = audio[a]
        assert at == sample and block == min(480, end*samples-at)
        assert due == origin+sample*1000000//48000 and sent >= due
        jitter.append(sent-due)
        a += 1
    for n in range(first, end):
        index, dropped, due, returned = video[v]
        assert index == n and due == origin+n*1000000//rate and dropped in (0, 1)
        if not dropped:
            pts, stamp = published[p]
            source = v if v < split else v+5
            assert pts == decoded[source][1] and due <= stamp <= returned
            # Interpolate from the actual sink write containing the first
            # audio sample of this picture. The two processes share CLOCK_MONOTONIC.
            at, count, _, delivered = audio[head+(n-first)*samples//480]
            assert at <= n*samples < at+count
            av.append(stamp-delivered-(n*samples-at)*1000000//48000)
            late.append(stamp-due)
            if n >= continuous:
                steady.append(stamp-due)
            p += 1
        v += 1
assert (a, v, p) == (len(audio), len(video), len(published))
assert origins[1]-origins[0] >= 100000
log = Path("timeline.log").read_text()
counts = re.findall(r"TIMELINE_WORKER frames=(\d+) reads=(\d+) discarded=(\d+)", log)
assert len(counts) == 2
for (shown, read, discarded), total, group in zip(counts, [split, frames-rate], (video[:split], video[split:])):
    assert int(read) == int(shown) and int(shown) == sum(not drop for _, drop, *_ in group)
    assert int(discarded) == total-int(shown)
parent, children, wall, recycled = map(int, re.search(
    r"TIMELINE_CPU player_us=(\d+) children_us=(\d+) wall_us=(\d+) recycled=(\d+)", log).groups())
assert recycled == p and min(parent, children, wall) > 0
print(f"TIMELINE_1080P{rate} decoded={len(decoded)} presented={p} preroll=5 dropped={v-p} early=0 pause_us={origins[1]-origins[0]} "
      f"seek={split}->{restart} pcm_stereo_frames={v*samples} sink=file pcm_p95_us={quantile(jitter,95)}")
print(f"TIMELINE_VA waits={len(decoded)} reads={p} skipped_before_read={len(decoded)-p} "
      f"saved_bytes_each_way={(len(decoded)-p)*1920*1088*3//2}")
print(f"TIMELINE_CLOCK late_p50_us={quantile(late,50)} late_p95_us={quantile(late,95)} late_max_us={max(late)} "
      f"av_abs_p95_us={quantile(list(map(abs,av)),95)} av_min_us={min(av)} av_max_us={max(av)} "
      f"cpu_core_pct={(parent+children)*100/wall:.1f} VA=MODEL GL=llvmpipe scanout=NOT_RUN")
print(f"TIMELINE_CONTINUOUS after_frame={continuous} expected={frames-continuous} presented={len(steady)} "
      f"dropped={frames-continuous-len(steady)} late_p95_us={quantile(steady,95)}")
