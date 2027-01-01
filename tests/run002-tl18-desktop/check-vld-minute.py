#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Require the complete 60 s VLD model and reject mixed CPU evidence."""
import importlib.util
from pathlib import Path
import re
import sys

here = Path(__file__).resolve().parent
path = here.parents[1] / "experiments/run002/integration/review-av.py"
spec = importlib.util.spec_from_file_location("check", path)
reader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(reader)
log = Path(sys.argv[1]).read_text()
info = reader.evaluate_capture(log, 60, vld=True)
m = info["metrics"]
w = info["worker"]
assert w["frames"] == 3780 and w["model"] and w["ram_bytes"] == 3780*3110400
assert w["engine_verdict"] == info["hardware_verdict"] == "NONE"
assert m["views"] == m["paired"] == 3600 and m["window_us"] == m["audio_covered_us"] == 60000000
assert m["abs_av_p99_us"] == m["bad_ids"] == m["repeated_ids"] == m["skipped_ids"] == 0
assert re.search(r"^VLD_MODEL cpu_pixels=1 staged=3780 idr=63 p=3717 reuse=[1-9][0-9]+ VCS=NOT_RUN$",
                 log, re.MULTILINE)
assert "COPY_V3 frames=3780 images=1 maps=3780 closed=1" in log
for old, new in (("ram_bytes=", "ram_bytes=1"), ("VLD_FRAME", "VLD_CLOSE"),
                 ("VLD_OPEN", "VLD_FRAME"), ("VLD_CLOSE", "VLD_LOST"),
                 ("decode=PRIVATE_VLD", "decode=CPU"), ("close=OK", "close=FAIL"),
                 (str(w["pid"])+" 17000 3110400 ", str(w["pid"])+" 16000 3110400 "),
                 ("N150_MEDIAKIT open", "N150_MEDIAKIT source=cpu\nN150_MEDIAKIT open")):
    assert old in log, old
    try:
        reader.evaluate_capture(log.replace(old, new, 1), 60, vld=True)
    except ValueError:
        continue
    raise AssertionError("accepted changed VLD capture "+old)
for fps, vld in ((60,False), (30,True), (0,True)):
    try:
        reader.evaluate_capture(log, fps, vld=vld)
    except ValueError:
        continue
    raise AssertionError("wrong capture route accepted")
print("AV_VLD_HOST=PASS model=1 frames=3780 views=3600 paired=3600 yuv=CPU_REFERENCE "
      "mixer=MOCK clock=MOCK altered=8 wrong_route=3 VCS=NOT_RUN")

stats = info["analysis"]["vld_delivery"]
assert stats["status"] == "COUNTED" and (stats["first_id"], stats["last_id"]) == (150,3749)
assert stats["views"] == stats["shown_ids"] == stats["copied_ids"] == stats["expected"] == 3600
assert stats["not_copied_ids"] == stats["copied_not_shown_ids"] == stats["repeat_views"] == 0
assert stats["copy_interval_us"] == dict(n=3599,min=16666,p50=16667,p95=16667,p99=16667,max=16667)
assert stats["copy_to_sync_record_us"]["max"] == stats["later_copies_before_stage"]["max"] == 0
assert info["scanout"] == info["speaker"] == "UNMEASURED"

# Keep sequence numbers, PTS, pixel labels and the native totals. A VLD
# callback recorded after staging used to be accepted until VIEW_SYNC.
lines = log.splitlines()
idx = next(i for i,s in enumerate(lines) if " VLD_FRAME " in s and s.endswith(" 300"))
frame, stage = (s.split() for s in lines[idx:idx+2])
assert stage[4] == "BITMAP_STAGE" and frame[5] == frame[9] == stage[5]
for delta, message in [(0, "not available before"), (1, "predates"), (-20000, "clock regression")]:
    altered = lines.copy()
    if not delta:
        altered[idx] = " ".join(frame[:4]+stage[4:])
        altered[idx+1] = " ".join(stage[:4]+frame[4:])
    else:
        copy = frame[:]
        copy[5] = copy[9] = str(int(frame[5])+delta)
        altered[idx] = " ".join(copy)
        if delta < 0:
            previous = next(i for i,s in enumerate(lines) if " VLD_FRAME " in s and s.endswith(" 299"))
            prev = lines[previous].split()
            prev[9] = str(int(copy[9])-1)  # callbacks ordered, previous record still in progress
            altered[previous] = " ".join(prev)
    try:
        reader.evaluate_capture("\n".join(altered), 60, vld=True)
    except ValueError as exc:
        assert message in str(exc), exc
    else:
        raise AssertionError("accepted out-of-order VLD copy")

events = reader.playback.EVENTS | {"VLD_OPEN", "VLD_FRAME", "VLD_CLOSE"}
rows, = reader.playback.traces(lines,65536,events=events).values()
coverage = info["analysis"]["frames"]
# Change only the local timestamps. Output clock and media PTS remain fixed.
lagged = [r._replace(local=r.local-700,observed=r.observed-750) if r.type=="VLD_FRAME"
          else r._replace(local=r.local-200) if r.type=="BITMAP_STAGE" else r for r in rows]
lag = reader.vld_delivery(lagged,coverage)
for name,value in (("copy_to_stage_us",550), ("stage_to_sync_record_us",200),
                   ("copy_to_sync_record_us",750)):
    assert lag[name] == dict(n=3600,min=value,p50=value,p95=value,p99=value,max=value)
# Unit test the independent accounting, including both ends of the window:
# no copy of the last ID, a repeat in place of one copy and a preroll image.
mixed = []
for r in rows:
    if r.type=="VLD_FRAME" and r.detail>=3749:
        continue
    if r.type=="VIEW_SYNC" and r.detail in (150,300,3749):
        r = r._replace(detail=r.detail-1)
    mixed.append(r)
views = [r for r in mixed if r.type=="VIEW_SYNC" and 3500000<=r.pts<63500000]
summary = reader.frame_coverage(mixed,3500000,60,views)
miss = reader.vld_delivery(mixed,summary)
assert miss["copied_ids"] == 3599 and miss["shown_ids"] == 3597
assert miss["copied_not_shown_ids"] == 2 and miss["not_copied_ids"] == 1
assert miss["repeat_views"] == 2 and miss["outside_window_views"] == 1
assert miss["later_copies_before_stage"]["max"] == 1
assert miss["not_copied_ids"] + miss["copied_not_shown_ids"] == summary["missing_ids"]
unknown = reader.vld_delivery(rows,dict(status="UNRESOLVED"))
assert unknown["status"] == "UNRESOLVED" and "not_copied_ids" not in unknown
print("AV_VLD_MATCH=PASS frames=150..3749 matched=3600 chronology_rejected=3 "
      "synthetic_delay_us=550+200 repeats=2 missing=3 unaligned=UNRESOLVED scanout=UNMEASURED")
