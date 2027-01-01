#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recompute the private --suite-av result from the released node trace."""
from bisect import bisect_right
from collections import Counter
import importlib.util
import json
from pathlib import Path
import re
import sys

spec = importlib.util.spec_from_file_location("playback", Path(__file__).with_name("review-playback.py"))
playback = importlib.util.module_from_spec(spec)
spec.loader.exec_module(playback)
NUMBER = r"(?:0|-?[1-9][0-9]{0,18})"
RESULT = re.compile(r"N150_AV_RESULT state=(RECORDED|BLOCKED) phase=([a-z_]+) closed=1 "
                    r"decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE")
ROUTE = re.compile(f"N150_AV_ROUTE mixer=({NUMBER}) output=({NUMBER}) clock=({NUMBER})")
FIELDS = ("clock publications media_us real_us clock_delta_us primary_us samples views "
          "skipped_ids repeated_ids bad_ids video_events_lost audio_misses paired "
          "abs_av_p95_us abs_av_p99_us sync_late_p95_us cadence_p50_us cadence_p95_us "
          "cadence_p99_us paused seeks opens reopened").split()
METRICS = re.compile("N150_AV_METRICS"+"".join(" "+k+"=("+NUMBER+")" for k in FIELDS))


def require(value, message):
    if not value:
        raise ValueError(message)


def q(samples, level):
    return sorted(samples)[(len(samples)*level-1)//100] if samples else -1


def measure(rows, clock):
    # Rows are in reservation order. An audio write observed after a video
    # callback cannot retroactively qualify that callback's coverage.
    counts = Counter(r.type for r in rows)
    first, last = None, None
    samples = skipped = duplicates = bad = paused = 0
    base = floor = previous = None
    awaiting_pause = primary = False
    items, clocks, cadence, skew, late = [], [], [], [], []
    starts, spans = [], []
    seek = None
    for r in rows:
        kind = r.type
        if kind in {"OPEN_REQUEST", "SEEK", "CLOSE", "STATE"}:
            starts, spans = [], []
            previous = floor = None
            if kind == "OPEN_REQUEST":
                require(r.detail > 0, "missing item ID")
                primary = not items
                items.append(r.detail)
                base = None
            elif kind == "STATE":
                if base is not None and r.detail == 1 and r.pts >= 0:
                    floor = base+r.pts
            else:
                primary = False
                if kind == "SEEK":
                    require(100 == r.detail and paused == 1, "wrong target or pause sequence")
                    seek = r
        elif kind == "OPEN_RESULT":
            require(items and not r.detail and r.pts >= 0, "failed open")
            base = r.pts
        elif kind == "PAUSE_REQUEST":
            primary = False
            awaiting_pause = True
        elif kind == "VIDEO_STATE" and not r.detail and awaiting_pause and r.source == clock:
            paused += 1
            awaiting_pause = False
        elif kind == "SEEK_HANDLED":
            require(seek and r.local >= seek.local and 0 <= r.detail < 600, "seek notification")
        elif kind == "OUTPUT_CLOCK":
            require(r.source == clock and r.duration > 0 and r.pts >= 0 and
                    0 <= r.observed-r.duration <= 250000 and
                    (not clocks or (clocks[-1].duration < r.duration and clocks[-1].pts < r.pts
                                    and clocks[-1].detail <= r.detail)), "stale output clock")
            clocks.append(r)
        elif kind in {"AUDIO_SAMPLE", "VIEW_SYNC"}:
            if floor is None or r.source != clock or r.pts < floor or r.observed < 0:
                continue
            if kind == "AUDIO_SAMPLE":
                require(0 < r.duration <= 1000000 and 0 <= r.detail < 1152000
                        and (not spans or spans[-1].pts+spans[-1].duration <= r.pts), "audio span")
                starts.append(r.pts)
                spans.append(r)
                samples += 1
                continue
            if not 0 <= r.detail < 600 or previous and r.observed < previous.observed or len(late) >= 2048:
                bad += 1
                continue
            if primary:
                if first is None:
                    first = r.observed
                last = r.observed
            if previous:
                cadence.append(r.observed-previous.observed)
                step = r.detail-previous.detail
                skipped += max(0, step-1)
                duplicates += step == 0
                bad += step < 0
            previous = r
            late.append(max(0, r.observed-r.pts))
            i = bisect_right(starts, r.pts)-1
            if i >= 0 and r.pts < spans[i].pts+spans[i].duration:
                sample_us = spans[i].detail*1000000//48000 + (r.pts-spans[i].pts)
                skew.append(abs(r.detail*40000-sample_us))
    require(len(items) == counts["OPEN_RESULT"] == 3 and items[0] == items[2] != items[1]
            and counts["CLOSE"] == 1 and not counts["DIRECT_RETURN"], "A-B-A lifecycle")
    require(paused == counts["PAUSE_REQUEST"] == counts["SEEK"] == counts["SEEK_HANDLED"] == 1,
            "missing transport action")
    require(len(clocks) >= 100 and {r.detail for r in clocks} == set(range(1, 6)),
            "missing clock observations")
    media = clocks[-1].pts-clocks[0].pts
    wall = clocks[-1].duration-clocks[0].duration
    require(first is not None and min(media, wall, last-first) >= 12000000 and len(skew) >= 100,
            "insufficient sampling")
    return dict(zip(FIELDS, (clock, len(clocks), media, wall, media-wall, last-first, samples,
        len(late), skipped, duplicates, bad,
        sum(counts[k] for k in ("VIDEO_SKIP", "BITMAP_DROP", "VIEW_MISS", "VIDEO_ERROR")),
        sum(counts[k] for k in ("AUDIO_CACHE_MISS", "AUDIO_DROP", "AUDIO_MISS", "AUDIO_SILENCE")),
        len(skew), q(skew, 95), q(skew, 99), q(late, 95), q(cadence, 50), q(cadence, 95),
        q(cadence, 99), paused, counts["SEEK_HANDLED"], len(items), 1)))


MINUTE_FIELDS = ("fps clock publications max_clock_gap_us startup_us warmup_us window_us "
                 "media_us real_us cpus player_cpu_us system_busy_us player_milli_cores "
                 "system_busy_permille expected views view_span_us skipped_ids repeated_ids "
                 "bad_ids video_events_lost audio_misses samples paired abs_av_p95_us abs_av_p99_us "
                 "sync_late_p95_us sync_late_p99_us cadence_p50_us cadence_p95_us cadence_p99_us "
                 "cadence_max_us long_intervals longest_run bitmap_stages shared_stages "
                 "bitmap_copy_bytes audio_covered_us audio_max_gap_us pair_span_us "
                 "late_syncs longest_late_sync_run").split()
MINUTE = re.compile("N150_AV_MINUTE"+"".join(" "+k+"=("+NUMBER+")" for k in MINUTE_FIELDS))


def frame_coverage(rows, start, fps, views):
    # Both fixtures have unique, consecutive pixel labels. Count each one
    # only once. The native skipped_ids counter describes *interior* jumps.
    # An ID at the edge can be missing without producing any such jump.
    expected = 60*fps
    pts = {v.pts for v in views}
    out = dict(scope="VIEW_SYNC", expected=expected, unique_pts=len(pts),
               repeated_pts=len(views)-len(pts), status="UNRESOLVED")
    base = next(r.pts for r in rows if r.type == "OPEN_RESULT")
    states = [r for r in rows if r.type == "STATE" and 0 <= base+r.pts <= start]
    if base < 0 or not states:
        return out
    state = states[-1]
    # TimeForFrame in the pinned 1x player truncates fractions of a us.
    # Do not silently align a different timeline to its first visible ID.
    if (state.detail != 1 or min(state.observed, state.duration) < 0
            or state.pts != state.duration*1000000//fps
            or any(r.type == "STATE" and start < base+r.pts < start+60000000 for r in rows)):
        return out
    def frame_at_or_after(t):
        return ((t-base)*fps+999999)//1000000
    first = state.observed+frame_at_or_after(start)-state.duration
    end = first+expected
    if first < 0 or end > 65*fps or any(base+frame_at_or_after(t)*1000000//fps != t for t in pts):
        return out
    slots = {frame_at_or_after(t)+state.observed-state.duration for t in pts}
    out.update(first_id=first, last_id=end-1, missing_pts=expected-len(slots))
    labels = [v.detail for v in views]
    if any(b < a for a, b in zip(labels, labels[1:])) or any(not 0 <= n < 65*fps for n in labels):
        return out
    selected = sorted({n for n in labels if first <= n < end})
    missing = expected-len(selected)
    boundaries = [first-1, *selected, end]
    out.update(status="COUNTED", distinct_ids=len(selected),
               outside_window=sum(not first <= n < end for n in labels),
               missing_ids=missing, missing_fraction=missing/expected,
               longest_missing_run=max(b-a-1 for a, b in zip(boundaries, boundaries[1:])))
    return out


def phase_stats(pairs, start, fps, scope):
    # Source time of the video label minus source time of the corresponding
    # PCM sample. Both timestamps refer to the same output-clock PTS.
    offsets = [offset for _, offset in pairs]
    # Multiple callbacks for one PTS must not manufacture edge coverage.
    unique = dict(pairs)
    def edge(t):
        values = [value for pts, value in unique.items() if t <= pts < t+1000000]
        return q(values, 50) if len(values) >= fps//2 else None
    begin, end = edge(start), edge(start+59000000)
    return dict(scope=scope, pairs=len(offsets),
                signed_min_us=min(offsets, default=None), signed_max_us=max(offsets, default=None),
                abs_p95_us=q([abs(v) for v in offsets], 95) if offsets else None,
                abs_max_us=max(map(abs, offsets), default=None),
                first_second_p50_us=begin, last_second_p50_us=end,
                drift_us=end-begin if begin is not None and end is not None else None)


def minute(rows, clock, fps):
    counts = Counter(r.type for r in rows)
    for name in ("RATE_OPEN", "RATE_FORMAT", "RATE_START", "RATE_END", "OPEN_REQUEST", "OPEN_RESULT"):
        require(counts[name] == 1, "missing or repeated "+name)
    require(not any(counts[k] for k in ("SEEK", "PAUSE_REQUEST", "REPLAY", "DIRECT_RETURN")),
            "interruption in steady test")
    when = {r.type: i for i, r in enumerate(rows) if r.type.startswith("RATE_") or r.type.startswith("OPEN_")}
    require(when["RATE_OPEN"] < when["OPEN_REQUEST"] < when["OPEN_RESULT"]
            < when["RATE_FORMAT"] < when["RATE_START"] < when["RATE_END"]
            and not rows[when["OPEN_RESULT"]].detail,
            "bad startup sequence")
    fmt = rows[when["RATE_FORMAT"]]
    require((fmt.source, fmt.pts, fmt.duration, fmt.observed, fmt.detail) ==
            (1920, 1080, 1000000, 48000, 2), "unexpected negotiated A/V format")
    launch, start, end = [rows[when["RATE_"+s]] for s in ("OPEN", "START", "END")]
    require(launch.source == fps and 0 <= launch.pts < start.pts < end.pts and
            0 <= launch.local <= start.local < end.local, "invalid rate or timestamps")
    require(1 <= start.source == end.source <= 64 and
            0 <= start.observed <= end.observed and 0 <= start.detail <= end.detail and
            0 <= start.duration < end.duration, "invalid CPU readings")
    cpus = start.source
    wall = end.duration-start.duration
    player, busy = end.observed-start.observed, end.detail-start.detail
    require(60000000 <= wall <= 90000000 and end.pts-start.pts >= 59500000
            and max(player, busy) <= wall*cpus+1000000, "invalid CPU interval")
    for marker in (start, end):
        require(0 <= marker.local-marker.duration <= 1000000, "stale CPU snapshot")
    losses = misses = skipped = duplicates = bad = shared = copied = stages = 0
    samples = streak = longest = missed = 0
    late_syncs = late_streak = max_late_streak = 0
    covered = longest_gap = 0
    prior_end = start.pts
    paired_pts, views, pairs, sync_pairs = [], [], [], []
    awaiting_call = None
    first = start_sync = previous = previous_id = stage = None
    clocks, cadence, skew, late, starts, spans = [], [], [], [], [], []
    def audio_at(t):
        # Never extrapolate through silence, fill a hole from a later
        # callback, or infer the physical position of the DAC.
        ix = bisect_right(starts, t)-1
        if ix >= 0 and t < starts[ix]+spans[ix].duration:
            return spans[ix].detail*1000000//48000+t-starts[ix]
        return None

    stop = start.pts+60000000
    for i, r in enumerate(rows):
        phase = 6 if i < when["RATE_START"] else 7 if i < when["RATE_END"] else 8
        if phase == 7:
            losses += r.type in ("VIDEO_SKIP", "BITMAP_DROP", "VIEW_MISS", "VIDEO_ERROR")
            misses += r.type in ("AUDIO_CACHE_MISS", "AUDIO_DROP", "AUDIO_MISS", "AUDIO_SILENCE")
        if r.type == "OUTPUT_CLOCK":
            require(r.source == clock and r.detail == phase and r.duration > 0 and
                    0 <= r.observed-r.duration <= 250000 and r.pts >= 0 and
                    (not clocks or (r.pts > clocks[-1].pts and r.duration > clocks[-1].duration)),
                    "nonadvancing output clock or incorrect clock window")
            clocks.append(r)
        # A tracked Sync must return to the same consumer's SetBitmap call.
        # A stage by itself can legitimately be discarded or retried.
        if awaiting_call is not None and r.type in ("BITMAP_STAGE", "VIEW_SYNC", "BITMAP_CALL"):
            require(r.type == "BITMAP_CALL" and r.pts == awaiting_call.pts and r.source == clock
                    and r.detail == awaiting_call.detail and r.duration == 0
                    and awaiting_call.observed <= r.observed <= views[-1].observed
                    and views[-1].local <= r.local, "missing or mismatched bitmap return")
            awaiting_call = None
        if r.type not in ("AUDIO_SAMPLE", "VIEW_SYNC", "BITMAP_STAGE"):
            continue
        require(r.source == clock and r.pts >= 0 and r.observed >= 0, "different output time source")
        if r.type == "AUDIO_SAMPLE":
            require(0 < r.duration <= 1000000 and 0 <= r.detail < 3120000
                    and r.pts <= playback.MAX-r.duration and len(spans) < 32768
                    and (not spans or spans[-1].pts+spans[-1].duration <= r.pts), "audio span")
            spans.append(r)
            starts.append(r.pts)
            left, right = max(r.pts, start.pts), min(r.pts+r.duration, stop)
            if right > left:
                covered += right-left
                longest_gap = max(longest_gap, left-prior_end)
                prior_end = right
                samples += 1
            continue
        if r.type == "VIEW_SYNC" and first is None:
            first = r.observed
        if not start.pts <= r.pts < stop:
            continue
        if r.type == "BITMAP_STAGE":
            require(r.detail in (0, 1) and 1920*1080*2 <= r.duration <= 16*1024*1024,
                    "invalid bitmap extent")
            stage = r
            stages += 1
            shared += r.detail
            copied += 0 if r.detail else r.duration
            continue
        require(stage is not None and r.pts == stage.pts and stage.local <= r.local
                and 0 <= r.duration <= r.local-stage.local and len(late) < 4096
                and (previous is None or (r.observed >= previous and r.pts >= views[-1].pts)),
                "missing bitmap or regressing sync")
        views.append(r)
        awaiting_call, stage = stage, None
        if previous is None:
            start_sync = r.observed
        else:
            interval = r.observed-previous
            cadence.append(interval)
            slow = interval*fps > 1500000
            missed += slow
            streak = streak+1 if slow else 0
            longest = max(longest, streak)
        previous = r.observed
        late.append(max(0, r.observed-r.pts))
        missed_next = late[-1]*fps >= 1000000
        late_syncs += missed_next
        late_streak = late_streak+1 if missed_next else 0
        max_late_streak = max(max_late_streak, late_streak)
        if not 0 <= r.detail < 65*fps or previous_id is not None and r.detail < previous_id:
            bad += 1
            continue
        if previous_id is not None:
            skipped += max(0, r.detail-previous_id-1)
            duplicates += int(r.detail == previous_id)
        previous_id = r.detail
        video = r.detail*1000000//fps
        audio = audio_at(r.pts)
        if audio is not None:
            offset = video-audio
            skew.append(abs(offset))
            pairs.append((r.pts, offset))
            paired_pts.append(r.pts)
        audio = audio_at(r.observed)
        if audio is not None and start.pts <= r.observed < stop:
            sync_pairs.append((r.observed, video-audio))
    require(awaiting_call is None, "missing final bitmap return")
    publications = sum(r.detail == 7 for r in clocks)
    require(publications >= 100 and {r.detail for r in clocks} == {6, 7, 8}
            and clocks[-1].pts >= stop and start_sync is not None and previous-start_sync >= 58000000
            and len(skew) >= 100 and paired_pts[-1]-paired_pts[0] >= 58000000
            and launch.pts <= first < start.pts, "incomplete minute")
    max_gap = max(b.duration-a.duration for a, b in zip(clocks, clocks[1:]))
    values = (fps, clock, publications, max_gap, first-launch.pts, start.pts-launch.pts,
              60000000, end.pts-start.pts, wall, cpus, player, busy, 1000*player//wall,
              1000*busy//(wall*cpus), fps*60, len(late), previous-start_sync,
              skipped, duplicates, bad, losses, misses, samples, len(skew), q(skew, 95),
              q(skew, 99), q(late, 95), q(late, 99), q(cadence, 50), q(cadence, 95),
              q(cadence, 99), max(cadence), missed, longest, stages, shared, copied,
              covered, max(longest_gap, stop-prior_end), paired_pts[-1]-paired_pts[0],
              late_syncs, max_late_streak)
    steady = [c for c in clocks if c.detail == 7]
    real = steady[-1].duration-steady[0].duration
    media = steady[-1].pts-steady[0].pts
    av = phase_stats(pairs, start.pts, fps, "VIDEO_LABEL_MINUS_PCM_AT_PTS")
    av.update(output_clock_real_span_us=real, output_clock_minus_real_us=media-real)
    return dict(zip(MINUTE_FIELDS, values, strict=True)), {
        "frames": frame_coverage(rows, start.pts, fps, views),
        "av": av,
        "av_at_sync": phase_stats(sync_pairs, start.pts, fps, "VIDEO_LABEL_MINUS_PCM_AT_SYNC"),
        "max_sync_late_us": max(late),
        "sync_duration_us": playback.stats([v.duration for v in views]),
        "scanout": "UNMEASURED", "speaker": "UNMEASURED"}


def delivery(rows, fps, mixer, output):
    # Revalidate the negotiated mixer input and the actual output
    # independently. Their formats may legitimately differ.
    pcm, reads = [], []
    previous = None
    phase = 0
    for r in rows:
        if r.type == "RATE_START":
            phase = 1
        elif r.type == "RATE_END":
            phase = 2
        elif r.type in ("MIXER_PCM", "OUTPUT_PCM"):
            index = len(pcm) % 2
            require((r.type, r.source) == (("MIXER_PCM", mixer), ("OUTPUT_PCM", output))[index],
                    "unexpected PCM route")
            size = r.observed & 15
            require(1000 <= r.pts <= 1000000000 and 0 < r.duration < 1<<32
                    and 0 < r.observed < 1<<32 and size and r.detail > 0
                    and r.detail % (r.duration * size) == 0, "invalid PCM format")
            info = dict(node=r.source, rate_millihz=r.pts, channels=r.duration,
                        format=r.observed, buffer_bytes=r.detail)
            require(len(pcm)<2 or pcm[index] == info, "changed PCM route")
            pcm.append(info)
        elif r.type == "VIEW_SYNC":
            previous = r
        elif r.type == "LOGICAL_READ":
            require(fps and previous and r.source == previous.source == output
                    and r.pts == previous.pts and 0 < r.detail == previous.detail < 65*fps
                    and 0 <= r.observed-previous.observed <= 250000 and r.duration >= 0
                    and previous.local <= r.local and phase == 2*len(reads)
                    and (not reads or r.detail > reads[-1]['id']), "stale or missing logical video pixels")
            reads.append(dict(id=r.detail, pts_us=r.pts, read_us=r.duration))
    require(len(pcm) == (12 if fps else 16) and len(reads) == (2 if fps else 0),
            "missing route checks or logical reads")
    return dict(mixer_input=pcm[0], physical_output=pcm[1], route_checks=len(pcm)//2,
                app_server_logical=reads)


def vld_route(lines, rows, pid, *, complete=True):
    worker = frames = 0
    last = -1
    closed = False
    size = 1920*1080*3//2
    for r in rows:
        if r.type == "VIEW_SYNC":
            require(0 <= r.detail < frames, "view without completed VLD image")
        if not r.type.startswith("VLD_"):
            continue
        require(not closed and 0 <= r.observed <= r.local and r.observed >= last
                and r.source > 0 and r.source != pid, "invalid VLD event")
        last = r.observed
        if r.type == "VLD_OPEN":
            require(not worker and not (r.pts or r.duration or r.detail), "duplicate VLD open")
            worker = r.source
        elif r.type == "VLD_FRAME":
            require(worker == r.source and r.detail == frames < 3900 and r.duration == size
                    and r.pts == ((frames*1000+30)//60)*1000, "missing or mismatched VLD picture")
            frames += 1
        else:
            require(r.type == "VLD_CLOSE" and r.source == worker and r.pts == 0
                    and r.detail == frames and r.duration == size*frames, "missing VLD completion")
            closed = True
    require(closed and (3480 if complete else 0) < frames <= 3900, "incomplete VLD worker")
    messages = [line for line in lines if "N150_MEDIAKIT " in line]
    require(messages == [
        f"N150_MEDIAKIT open=OK codec=AVC_IP worker={worker} output=RAM submit=NOT_RUN",
        f"N150_MEDIAKIT source=private-va frames={frames} ram_bytes={frames*size} close=OK"
    ] and not any("N150_VLD_FAILURE" in line for line in lines), "worker log mismatch")
    return dict(pid=worker, frames=frames, ram_bytes=frames*size, codec="AVC_IP",
                engine_verdict="NONE", model=any(line.startswith("VLD_MODEL ") for line in lines))



def vld_delivery(rows, coverage):
    """Match pixel IDs at sync with copies completed before bitmap staging.

    The trace orders events even when system_time() has not ticked. Compare
    local samples only, never output-clock timestamps against system_time().
    Counts at staging are trace positions, not decoder queue occupancy.
    """
    begin = next(r.pts for r in rows if r.type == "RATE_START")
    frames, shown = [], []
    to_stage, to_sync, total, ahead = [], [], [], []
    stage = None
    for r in rows:
        if r.type == "VLD_FRAME":
            # The same serial copy callback samples system_time() again
            # before returning to the decoder.
            require(not frames or frames[-1].local <= r.observed, "VLD copy clock regression")
            frames.append(r)
        elif begin <= r.pts < begin+60000000:
            if r.type == "BITMAP_STAGE":
                stage, count = r, len(frames)
            elif r.type == "VIEW_SYNC":
                # minute() checks PTS, call/return, extent and clock.
                require(stage is not None and 0 <= r.detail < count,
                        "VLD image not available before bitmap staging")
                frame = frames[r.detail]
                require(frame.local <= stage.local, "bitmap predates VLD copy")
                shown.append(r.detail)
                to_stage.append(stage.local-frame.observed)
                to_sync.append(r.local-stage.local)
                total.append(r.local-frame.observed)
                ahead.append(count-r.detail-1)
                stage = None
    out = dict(scope="VIEW_SYNC", status="UNRESOLVED", views=len(shown),
               repeat_views=len(shown)-len(set(shown)),
               copy_to_stage_us=playback.stats(to_stage),
               stage_to_sync_record_us=playback.stats(to_sync),
               copy_to_sync_record_us=playback.stats(total),
               later_copies_before_stage=playback.stats(ahead))
    if coverage["status"] != "COUNTED":
        return out
    first, end = coverage["first_id"], coverage["last_id"]+1
    # ID window, not a window of wall-clock timestamps. A copy may have
    # completed during preroll or after the last in-window presentation.
    selected = frames[first:end]
    visible = len({v for v in shown if first <= v < end})
    require(visible == coverage["distinct_ids"] and visible <= len(selected)
            and end-first == coverage["expected"], "VLD coverage mismatch")
    out.update(status="COUNTED", first_id=first, last_id=end-1, expected=end-first,
               copied_ids=len(selected), shown_ids=visible,
               copied_not_shown_ids=len(selected)-visible,
               not_copied_ids=end-first-len(selected),
               outside_window_views=coverage["outside_window"],
               copy_interval_us=playback.stats([b.observed-a.observed
                                               for a, b in zip(selected, selected[1:])]))
    return out


def evaluate_capture(text, fps=0, *, vld=False):
    require(fps in (0, 24, 30, 60), "invalid private A/V rate")
    require(not vld or fps == 60, "VLD requires the private 60 fps capture")
    fields, pattern, limit = (MINUTE_FIELDS, MINUTE, 12) if fps else (FIELDS, METRICS, 4)
    require(len(text) <= limit*1024*1024, "oversized A/V capture")
    if isinstance(text, bytes):
        text = text.decode("utf-8", errors="replace")
    require("\x00" not in text, "invalid A/V capture")
    lines = text.splitlines()
    tags = [r for r in lines if "N150_AV_" in r]
    def result(line):
        if not vld:
            return RESULT.fullmatch(line)
        route = "PRIVATE_VLD" if "state=RECORDED" in line else "NONE requested=PRIVATE_VLD"
        return re.fullmatch(RESULT.pattern.replace("decode=CPU", "decode="+route), line)
    results = [m for r in tags if (m := result(r))]
    routes = [m for r in tags if (m := ROUTE.fullmatch(r))]
    totals = [m for r in tags if (m := pattern.fullmatch(r))]
    require(len(results) == 1 and len(routes) <= 1 and len(totals) <= 1
            and len(tags) == 1+len(routes)+len(totals), "unknown or malformed A/V result")
    state, phase = results[0].groups()
    out = dict(state=state, phase=phase, decode="PRIVATE_VLD" if vld else "CPU", hardware_verdict="NONE",
               speaker="UNMEASURED", scanout="UNMEASURED")
    if fps:
        out["fps"] = fps
        require(not totals or int(totals[0].group(1)) == fps, "wrong sample rate")
    if state == "BLOCKED":
        if vld:
            out.update(decode="NONE", requested="PRIVATE_VLD")
        require((vld and phase=="worker") or
                phase in ("screen_or_roster", "clock", "output", "mixer", "open", "incomplete"),
                "unknown refusal")
        return out
    require(phase == "complete" and routes and totals, "incomplete result")
    mixer, output, clock = map(int, routes[0].groups())
    require(mixer > 0 and output == clock > 0 and output != mixer, "invalid physical clock route")
    events = playback.EVENTS | ({"VLD_OPEN", "VLD_FRAME", "VLD_CLOSE"} if vld else set())
    streams = playback.traces(lines, 65536 if fps else 16384, events=events)
    require(len(streams) == 1, "expected one controller")
    (pid, serial), rows = next(iter(streams.items()))
    if vld:
        out["worker"] = vld_route(lines, rows, pid)
    if fps:
        observed, out["analysis"] = minute(rows, clock, fps)
        if vld:
            out["analysis"]["vld_delivery"] = vld_delivery(rows, out["analysis"]["frames"])
    else:
        observed = measure(rows, clock)
    reported = dict(zip(fields, map(int, totals[0].groups())))
    require(observed == reported, "metric disagreement " +
            ",".join(k for k in fields if observed[k] != reported[k]))
    return dict(**out, pid=pid, controller=serial, metrics=observed,
                delivery=delivery(rows, fps, mixer, output))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("usage: review-av.py av.log [24|30|60|60-vld]")
    vld = len(sys.argv) == 3 and sys.argv[2] == "60-vld"
    fps = 60 if vld else int(sys.argv[2]) if len(sys.argv) == 3 else 0
    with Path(sys.argv[1]).open("rb") as stream:
        data = stream.read((12 if fps else 4)*1024*1024+1)
        print(json.dumps(evaluate_capture(data, fps, vld=vld), sort_keys=True, indent=2))
