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


frames = int(sys.argv[1])*24
assert 96 <= frames <= 1440
segments = ((0, 24), (24, 48), (29, frames))
audio, video, decoded, published = (rows(k) for k in ("audio", "video", "decoded", "published"))
ref = Path("reference.raw").read_bytes()
assert len(ref) == frames*2000*4 and any(ref)
assert Path("rendered.raw").read_bytes() == b"".join(ref[a*8000:b*8000] for a, b in segments)
assert [n for n, pts in decoded] == [*range(48), *range(24, frames)]
assert all(abs(pts*24-n*1000000) <= 12000 for n, pts in decoded)
assert [n for n, *_ in video] == [*range(48), *range(29, frames)]
assert len(published) == sum(not drop for _, drop, _, _ in video)
assert all(row[1] > prev[1] for prev, row in zip(published, published[1:]))
assert any(drop for n, drop, *_ in video if 12 <= n < 16)
assert any(drop for n, drop, *_ in video if 54 <= n < 58)
a = v = p = 0
steady = []
origins, late, av, jitter = [], [], [], []
for first, end in segments:
    origin = audio[a][2] - first*1000000//24
    origins.append(origin)
    head = a
    for sample in range(first*2000, end*2000, 480):
        at, block, due, sent = audio[a]
        assert at == sample and block == min(480, end*2000-at)
        assert due == origin+sample*1000000//48000 and sent >= due
        jitter.append(sent-due)
        a += 1
    for n in range(first, end):
        index, dropped, due, returned = video[v]
        assert index == n and due == origin+n*1000000//24 and dropped in (0, 1)
        if not dropped:
            pts, stamp = published[p]
            source = v if v < 48 else v+5
            assert pts == decoded[source][1] and due <= stamp <= returned
            # Interpolate from the actual sink write containing the first
            # audio sample of this picture. The two processes share CLOCK_MONOTONIC.
            at, count, _, delivered = audio[head+(n-first)*2000//480]
            assert at <= n*2000 < at+count
            av.append(stamp-delivered-(n*2000-at)*1000000//48000)
            late.append(stamp-due)
            if n >= 72:
                steady.append(stamp-due)
            p += 1
        v += 1
assert (a, v, p) == (len(audio), len(video), len(published))
assert origins[1]-origins[0] >= 100000
log = Path("timeline.log").read_text()
counts = re.findall(r"TIMELINE_WORKER frames=(\d+) reads=(\d+) discarded=(\d+)", log)
assert len(counts) == 2
for (shown, read, discarded), total, group in zip(counts, [48, frames-24], (video[:48], video[48:])):
    assert int(read) == total and int(shown) == sum(not drop for _, drop, *_ in group)
    assert int(discarded) == total-int(shown)
parent, children, wall, recycled = map(int, re.search(
    r"TIMELINE_CPU player_us=(\d+) children_us=(\d+) wall_us=(\d+) recycled=(\d+)", log).groups())
assert recycled == p and min(parent, children, wall) > 0
print(f"TIMELINE_1080P24 decoded={len(decoded)} presented={p} preroll=5 dropped={v-p} early=0 pause_us={origins[1]-origins[0]} "
      f"seek=48->29 pcm_stereo_frames={v*2000} sink=file pcm_p95_us={quantile(jitter,95)}")
print(f"TIMELINE_CLOCK late_p50_us={quantile(late,50)} late_p95_us={quantile(late,95)} late_max_us={max(late)} "
      f"av_abs_p95_us={quantile(list(map(abs,av)),95)} av_min_us={min(av)} av_max_us={max(av)} "
      f"cpu_core_pct={(parent+children)*100/wall:.1f} VA=MODEL GL=llvmpipe scanout=NOT_RUN")
print(f"TIMELINE_CONTINUOUS after_frame=72 expected={frames-72} presented={len(steady)} "
      f"dropped={frames-72-len(steady)} late_p95_us={quantile(steady,95)}")
