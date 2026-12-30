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


def evaluate_capture(text):
    if isinstance(text, bytes):
        text = text.decode("utf-8", errors="replace")
    require(len(text) <= 4*1024*1024 and "\x00" not in text, "oversized or invalid A/V capture")
    lines = text.splitlines()
    tags = [r for r in lines if "N150_AV_" in r]
    results = [m for r in tags if (m := RESULT.fullmatch(r))]
    routes = [m for r in tags if (m := ROUTE.fullmatch(r))]
    totals = [m for r in tags if (m := METRICS.fullmatch(r))]
    require(len(results) == 1 and len(routes) <= 1 and len(totals) <= 1
            and len(tags) == 1+len(routes)+len(totals), "unknown or malformed A/V result")
    state, phase = results[0].groups()
    out = dict(state=state, phase=phase, decode="CPU", hardware_verdict="NONE",
               speaker="UNMEASURED", scanout="UNMEASURED")
    if state == "BLOCKED":
        require(phase in ("screen_or_roster", "clock", "output", "mixer", "open", "incomplete"),
                "unknown refusal")
        return out
    require(phase == "complete" and routes and totals, "incomplete result")
    mixer, output, clock = map(int, routes[0].groups())
    require(mixer > 0 and output == clock > 0 and output != mixer, "invalid physical clock route")
    streams = playback.traces(lines)
    require(len(streams) == 1, "expected one controller")
    (pid, serial), rows = next(iter(streams.items()))
    observed = measure(rows, clock)
    reported = dict(zip(FIELDS, map(int, totals[0].groups())))
    require(observed == reported, "metric disagreement " +
            ",".join(k for k in FIELDS if observed[k] != reported[k]))
    return dict(**out, pid=pid, controller=serial, metrics=observed)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: review-av.py av.log")
    with Path(sys.argv[1]).open("rb") as stream:
        print(json.dumps(evaluate_capture(stream.read(4*1024*1024+1)), sort_keys=True, indent=2))
