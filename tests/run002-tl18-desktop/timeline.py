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


if not __debug__:
    raise RuntimeError("Run timeline verification without Python optimization")
soak = sys.argv[3:] == ["--soak"]
assert soak or len(sys.argv) == 3
seconds, rate = map(int, sys.argv[1:3])
assert (45 if soak else 4) <= seconds <= 60 and rate in (24, 30, 60)
frames, samples = seconds*rate, 48000//rate
split, restart, continuous = 2*rate, rate+5, 3*rate
segments = [(0, rate), (rate, split), (restart, frames)]
if soak:
    segments.append((0, frames))
audio, video, decoded, published = (rows(k) for k in ("audio", "video", "decoded", "published"))
workers = rows("worker") if soak else []
if soak:
    assert len(workers) == len(published)
ref = Path("reference.raw").read_bytes()
assert len(ref) == frames*samples*4 and any(ref)
assert Path("rendered.raw").read_bytes() == b"".join(ref[a*samples*4:b*samples*4] for a, b in segments)
assert [n for n, pts in decoded] == [*range(split), *range(rate, frames), *range(frames if soak else 0)]
assert all(abs(pts*rate-n*1000000) <= 500*rate for n, pts in decoded)
assert [n for n, *_ in video] == [n for a, b in segments for n in range(a, b)]
assert len(published) == sum(not drop for _, drop, _, _ in video)
assert all(row[1] > prev[1] for prev, row in zip(published, published[1:]))
if not soak:
    assert any(drop for n, drop, *_ in video if rate//2 <= n < rate//2+4)
    assert any(drop for n, drop, *_ in video if split+6 <= n < split+10)
a = v = p = 0
steady = []
origins, late, av, jitter = [], [], [], []
service, waits, oversleep, returned_at, packet_av = [], [], [], [], []
for first, end in segments:
    origin = audio[a][2] - first*1000000//rate
    origins.append(origin)
    head, start = a, p
    run, runs = 0, []
    for sample in range(first*samples, end*samples, 480):
        at, block, due, sent = audio[a]
        assert at == sample and block == min(480, end*samples-at)
        assert due == origin+sample*1000000//48000 and sent >= due
        jitter.append(sent-due)
        a += 1
    for n in range(first, end):
        index, dropped, due, returned = video[v]
        assert index == n and due == origin+n*1000000//rate and dropped in (0, 1)
        if dropped:
            assert first < n < end-1 and returned > origin+(n+1)*1000000//rate
            run += 1
            assert run <= 15
        else:
            if run:
                runs.append(run)
                run = 0
            pts, stamp = published[p]
            source = v if v < split else v+5
            assert pts == decoded[source][1] and due <= stamp <= returned
            # Interpolate from the actual sink write containing the first
            # audio sample of this picture. The two processes share CLOCK_MONOTONIC.
            at, count, _, delivered = audio[head+(n-first)*samples//480]
            assert at <= n*samples < at+count
            av.append(stamp-delivered-(n*samples-at)*1000000//48000)
            late.append(stamp-due)
            if soak:
                # Quantization to the Matroska time base moves a PTS by
                # up to half a millisecond relative to the nominal cadence.
                packet_av.append(stamp-delivered-(pts-at*1000000//48000))
                submitted, requested, slept = workers[p]
                assert submitted > 0 and min(requested, slept) >= 0 and stamp >= submitted+slept
                assert not p or submitted > published[p-1][1]
                waits.append(slept)
                oversleep.append(max(0, slept-requested))
                service.append(stamp-submitted-slept)
                returned_at.append(returned-stamp)
            if n >= continuous:
                steady.append(stamp-due)
            p += 1
        v += 1
    assert not run and sum(runs) == end-first-(p-start)
    if soak:
        segment = late[start:p]
        print(f"SOAK_1080P{rate} segment={len(origins)} frames={first}..{end-1} shown={len(segment)} "
              f"dropped={sum(runs)} runs={len(runs)} longest={max(runs,default=0)} "
              f"late_p50_us={quantile(segment,50)} late_p95_us={quantile(segment,95)} "
              f"late_p99_us={quantile(segment,99)} late_max_us={max(segment)} "
              f"av_abs_p99_us={quantile([abs(x) for x in av[start:p]],99)} pcm_p99_us={quantile(jitter[head:a],99)} "
              f"packet_av_abs_p99_us={quantile([abs(x) for x in packet_av[start:p]],99)}")
        print(f"SOAK_COST segment={len(origins)} wait_mean_us={sum(waits[start:p])/len(segment):.1f} "
              f"oversleep_p99_us={quantile(oversleep[start:p],99)} "
              f"read_to_publish_ex_wait_p50_us={quantile(service[start:p],50)} "
              f"read_to_publish_ex_wait_p99_us={quantile(service[start:p],99)} "
              f"publish_to_return_p99_us={quantile(returned_at[start:p],99)}")
assert (a, v, p) == (len(audio), len(video), len(published))
assert origins[1]-origins[0] >= 100000
log = Path("timeline.log").read_text()
counts = re.findall(r"TIMELINE_WORKER frames=(\d+) reads=(\d+) discarded=(\d+)", log)
tail = split+frames-restart
groups = [(split, video[:split]), (frames-rate, video[split:tail])]
if soak:
    groups.append((frames, video[tail:]))
    model = [tuple(map(int, row)) for row in re.findall(
        r"SOAK_MODEL copy_us=(\d+) check_us=(\d+) cpu_us=(\d+) VA_reads=(\d+) updated=(\d+)", log)]
    player = [tuple(map(int, row)) for row in re.findall(r"SOAK_PLAYER cpu_us=(\d+) elapsed_us=(\d+)", log)]
    bitmaps = [tuple(map(int, row)) for row in re.findall(r"BITMAP verified=(\d+) saved=(\d+)", log)]
    transfers = [tuple(map(int, row)) for row in re.findall(r"TRANSFER VA_bytes=(\d+) GL_bytes=(\d+)", log)]
    assert len(model) == len(counts) == len(bitmaps) == len(transfers) == 3 and len(player) == 4
    for (_, _, _, reads, _), (va, gl) in zip(model, transfers):
        assert va == reads*1920*1088*3//2 and gl == reads*1920*1080
    for (_, _, cpu, reads, updated), (_, count, _), (copied, saved) in zip(model, counts, bitmaps):
        assert cpu > 0 and reads == int(count) == updated+1
        # Both back buffers begin with an unknown background. Afterwards
        # each retains 30 black rows at the top and 30 at the bottom.
        assert saved == max(0, reads-2)*960*60*4 and copied+saved == reads*960*600*4
    player_cpu, interval = player[-1]
    worker_cpu = model[-1][2]
    assert player_cpu > 0 and interval >= seconds*1000000
    print(f"SOAK_MODEL mean_copy_us={sum(row[0] for row in model)/p:.1f} "
          f"mean_check_us={sum(row[1] for row in model)/p:.1f} EOF=2 replay=1")
    print(f"SOAK_REPLAY player_us={player_cpu} worker_us={worker_cpu} elapsed_us={interval} "
          f"cpu_core_pct={(player_cpu+worker_cpu)*100/interval:.1f} worker_cpu_us_per_shown={worker_cpu/model[-1][3]:.1f} "
          f"VA_reads={model[-1][3]} GL_new_pairs=1 GL_updated_pairs={model[-1][4]} "
          f"bitmap_bytes={bitmaps[-1][0]} bitmap_saved={bitmaps[-1][1]}")
assert len(counts) == len(groups)
for (shown, read, discarded), (total, group) in zip(counts, groups):
    assert int(read) == int(shown) and int(shown) == sum(not drop for _, drop, *_ in group)
    assert int(discarded) == total-int(shown)
parent, children, wall, recycled = map(int, re.search(
    r"TIMELINE_CPU player_us=(\d+) children_us=(\d+) wall_us=(\d+) recycled=(\d+)", log).groups())
assert recycled == p and min(parent, children, wall) > 0
print(f"TIMELINE_1080P{rate} decoded={len(decoded)} presented={p} preroll=5 dropped={v-p} early=0 pause_us={origins[1]-origins[0]} "
      f"seek={split}->{restart} pcm_stereo_frames={v*samples} sink=file pcm_p95_us={quantile(jitter,95)}")
print(f"TIMELINE_VA waits={len(decoded)} reads={p} skipped_before_read={len(decoded)-p} "
      f"saved_va_bytes={(len(decoded)-p)*1920*1088*3//2} "
      f"skipped_gl_bytes={(len(decoded)-p)*1920*1080} reduced_gl_bytes={p*1920*(1088*3//2-1080)}")
print(f"TIMELINE_CLOCK late_p50_us={quantile(late,50)} late_p95_us={quantile(late,95)} late_max_us={max(late)} "
      f"av_abs_p95_us={quantile(list(map(abs,av)),95)} av_min_us={min(av)} av_max_us={max(av)} "
      f"cpu_core_pct={(parent+children)*100/wall:.1f} VA=MODEL GL=llvmpipe scanout=NOT_RUN")
if not soak:
    print(f"TIMELINE_CONTINUOUS after_frame={continuous} expected={frames-continuous} presented={len(steady)} "
          f"dropped={frames-continuous-len(steady)} late_p95_us={quantile(steady,95)}")
