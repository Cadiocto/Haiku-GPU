#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Summarize private GUI timing traces. Never issue a hardware verdict."""
from bisect import bisect_right
from collections import Counter, namedtuple
import json
from pathlib import Path
import sys

Row = namedtuple("Row", "type local source pts duration observed detail")
EVENTS = set("""OPEN_REQUEST OPEN_RESULT REPLAY UNCHANGED CLOSE SEEK SEEK_HANDLED
    STATE VIDEO_STATE AUDIO AUDIO_DROP AUDIO_SILENCE AUDIO_MISS DIRECT_RETURN
    AUDIO_CACHE_MISS PREFETCH PREFETCH_SKIP AUDIO_SAMPLE VIEW_SYNC VIEW_MISS OUTPUT_CLOCK PAUSE_REQUEST
    RATE_OPEN RATE_FORMAT RATE_START RATE_END BITMAP_STAGE MIXER_PCM OUTPUT_PCM LOGICAL_READ
    VIDEO_ERROR VIDEO_SKIP BITMAP_CALL BITMAP_DROP""".split())
MAX = 2**63 - 1
PREFIX = "N150_TIMING_V1_"


def traces(lines, limit=16384, *, events=EVENTS):
    streams, finished = {}, set()
    for line in lines:
        if PREFIX not in line:
            continue
        if not line.startswith(PREFIX):
            raise ValueError("interleaved trace")
        kind, pid, serial, *body = line.split()
        key = (int(pid), int(serial))
        if min(key) <= 0 or key in finished:
            raise ValueError("invalid or duplicate trace")
        rows = streams.setdefault(key, [])
        if kind == PREFIX+"ROW":
            seq, event, *values = body
            if len(values) != 6 or int(seq) != len(rows) or len(rows) >= limit or event not in events:
                raise ValueError("invalid record sequence or type")
            row = Row(event, *map(int, values))
            if row.local < 0 or any(abs(x) > MAX for x in row[1:]):
                raise ValueError("invalid timestamp or counter")
            rows.append(row)
        elif kind == PREFIX+"END":
            if list(map(int, body)) != [len(rows), 0]:
                raise ValueError("missing records or trace capacity exceeded")
            finished.add(key)
        else:
            raise ValueError("unknown trace record")
    if not finished or set(streams) != finished:
        raise ValueError("missing trace trailer")
    return streams


def stats(values):
    if not values:
        return {"n": 0}
    ordered = sorted(values)
    def p(level):
        return ordered[(len(ordered) * level - 1) // 100]
    return dict(n=len(values), min=ordered[0], p50=p(50), p95=p(95), p99=p(99), max=ordered[-1])


def summarize(rows):
    counts = Counter(r.type for r in rows)
    windows, opens, seeks, states = [], [], [], []
    issued, opened, pending = None, set(), []
    base, phase, boundary = None, None, None
    discontinuities = excluded = 0

    def finish():
        nonlocal phase
        if phase is None:
            return
        audio = phase.pop("AUDIO")
        starts = [r.pts for r in audio]
        phase["audio_submit_lead_us"] = stats([r.pts - r.observed for r in audio])
        for kind in ("BITMAP_CALL", "DIRECT_RETURN"):
            samples = phase.pop(kind)
            covered = submitted = 0
            for sample in samples:
                i = bisect_right(starts, sample.pts) - 1
                if i >= 0 and sample.pts < starts[i] + audio[i].duration:
                    covered += 1
                    submitted += audio[i].observed <= sample.observed
            phase[kind] = dict(service_minus_pts_us=stats([r.observed-r.pts for r in samples]),
                               audio_pts_covered=covered, submitted_by_service=submitted)
        windows.append(phase)
        phase = None

    for r in rows:
        kind = r.type
        if kind in ("OPEN_REQUEST", "CLOSE"):
            finish()
            issued = r if kind == "OPEN_REQUEST" else None
            base = boundary = None
            pending.clear()
        elif kind in ("OPEN_RESULT", "REPLAY", "UNCHANGED"):
            if not issued or issued.detail <= 0 or issued.local > r.local:
                raise ValueError("unmatched open result")
            item = issued.detail
            opened_ok = kind == "OPEN_RESULT" and r.detail == 0
            opens.append(dict(item=item, kind=kind, status=r.detail,
                              reopen=opened_ok and item in opened, elapsed_us=r.local-issued.local))
            if opened_ok:
                opened.add(item)
            base = r.pts if r.pts >= 0 and not r.detail else None
            issued = None
        elif kind == "SEEK":
            finish()
            boundary = None
            pending.append(r)
        elif kind == "SEEK_HANDLED":
            if pending:
                request = pending.pop(0)
                seeks.append(dict(requested=request.detail, notified=r.detail,
                                  callback_us=r.local-request.local))
        elif kind == "STATE":
            finish()
            # A request describes a future activation frame. Mark boundaries
            # conservatively and ignore in-flight buffers below that PTS.
            boundary = None
            if base is not None and r.detail == 1 and 0 <= r.pts <= MAX-base:
                boundary = r.pts+base
        elif kind == "VIDEO_STATE":
            states.append(dict(direction=r.detail, frame=r.duration, playlist_frame=r.observed,
                               pts_us=r.pts))
        elif kind in ("AUDIO", "BITMAP_CALL", "DIRECT_RETURN"):
            if (boundary is None or r.pts < boundary or r.source < 0 or r.observed < 0
                    or (kind == "AUDIO" and (r.duration <= 0 or r.pts > MAX-r.duration or r.detail))
                    or (kind == "DIRECT_RETURN" and r.detail)):
                excluded += 1
                continue
            if phase:
                prev = phase[kind][-1] if phase[kind] else None
                if (r.source != phase["source"] or (prev and (r.observed < prev.observed
                        or r.pts <= prev.pts or (kind == "AUDIO" and r.pts < prev.pts+prev.duration)))):
                    discontinuities += 1
                    finish()
            if phase is None:
                phase = dict(open_index=len(opens)-1, activation_pts_us=boundary, source=r.source,
                             AUDIO=[], BITMAP_CALL=[], DIRECT_RETURN=[])
            phase[kind].append(r)
    finish()
    return dict(scope="media_kit_calls_only", counts=counts, opens=opens,
                seek_notifications=seeks, video_states=states, forward_windows=windows,
                excluded=excluded, clock_or_order_breaks=discontinuities,
                panel_scanout="UNMEASURED", speaker_output="UNMEASURED", hardware_verdict="NONE")


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: review-playback.py PLAYER_STDERR")
    with Path(sys.argv[1]).open(errors="replace") as log:
        output = [dict(pid=key[0], controller=key[1], **summarize(rows))
                  for key, rows in traces(log).items()]
    print(json.dumps(output, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
