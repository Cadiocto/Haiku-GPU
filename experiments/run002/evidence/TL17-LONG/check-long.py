#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate the timed run without conflating CPU, wall, PCM and panel time."""
import csv
import math
from pathlib import Path
import re
import sys

TRACKS = ("h264_8", "hevc_10", "vp9_8", "av1_10", "hevc_8", "vp9_10", "av1_8")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def quantiles(values):
    seq = sorted(values)
    return "/".join(str(seq[math.ceil(q * len(seq)) - 1]) for q in (.5, .95, .99)) if seq else "none"


def summarize(label, rows):
    shown = [r for r in rows if r["shown_us"] >= 0]
    injected = sum(r["stall"] for r in rows)
    # A deliberate 26 ms delay affects later frames too. Report the entire
    # fault-injection segment separately from normal shared presentations.
    def metric(name):
        return quantiles(r[name] for r in rows)
    print(label, f'frames={len(rows)} shown_ram={len(shown)} drops={len(rows)-len(shown)}',
          f'injected={injected} cpu_us={metric("cpu_us")} decode_us={metric("decode_us")}',
          f'convert_us={metric("convert_us")} event_us={metric("consumer_us")}',
          "ram_late_us=" + quantiles(r["shown_us"] - r["due_us"] for r in shown),
          "projected_av_abs_us=" + quantiles(abs(r["shown_us"] - r["due_us"]
                                                   + r["pts_us"] - r["pcm_us"]) for r in shown))


def check(source):
    text = (source.parent / "control.log").read_text()
    require("PASS mode=realtime tracks=7 switches=6" in text, "missing final receipt")
    require(text.count("swscale_calls=0 channel_max=0 over_3=0/432") == 2, "matrix regression")
    with source.open(newline="") as stream:
        rows = [{k: int(v) if k != "codec" else v for k, v in row.items()}
                for row in csv.DictReader(stream)]
    require(len(rows) == 37170, "frame count")
    cursor = 0
    previous_wall = 0
    for name in TRACKS:
        ref = {}
        for round_id, first in enumerate((0, 90, 0)):
            group = rows[cursor:cursor + 1800 - first]
            cursor += len(group)
            dropped, prev_pts, prev_due = 0, None, None
            for i, row in enumerate(group, first):
                context = (name, round_id, i)
                require((row["codec"], row["round"], row["frame"]) == context, context)
                pts, due = row["pts_us"], row["due_us"]
                shown, done = row["shown_us"], row["finish_us"]
                require(pts == ((i + 2 * (i >= 120)) * 1000 + 15) // 30 * 1000, context)
                require(abs(pts - row["pcm_us"]) <= 500, context)
                require(done >= due and done > previous_wall, context)
                previous_wall = done
                for field in ("decode_us", "convert_us", "cpu_us", "consumer_us"):
                    require(row[field] >= 0, (context, field))
                require(row["shared"] == (round_id != 1), context)
                require(row["direct"] == (round_id != 1 and i != first), context)
                pause = row["pause_us"]
                require(pause >= 120000 if round_id == 0 and i == 45 else pause == 0, context)
                if i != first:
                    require(due - prev_due == pts - prev_pts + pause, context)
                prev_pts, prev_due = pts, due
                require(row["stall"] == (round_id == 1 and i == 135), context)
                if row["stall"]:
                    require(shown == -1 and done - due >= 26000, context)
                if shown == -1:
                    require(done - due >= 20000, (context, "drop without deadline miss"))
                    dropped += 1
                else:
                    require(due <= shown <= done, context)
                require(row["drops"] == dropped, context)
                if not round_id:
                    ref[i] = row["rgb_sample"]
                require(row["rgb_sample"] == ref[i], (context, "replay pixels"))
        recovery = re.findall(rf"^CORRUPT {name} resumed_pts=1000000 key=1 sample=(\d+) pcm_samples=2883200$",
                              text, re.M)
        require(recovery == [str(ref[30])], (name, "damaged key recovery"))
    print("HOST_REALTIME_PASS streams=7 frames=37170 switches=6 pause_resume=7 seek=21",
          "damaged_keys=7 PCM_samples=20182400 latency_us=p50/p95/p99")
    for name in TRACKS:
        summarize(name, [r for r in rows if r["codec"] == name])
    summarize("shared_normal", [r for r in rows if r["shared"]])
    summarize("private_with_stalls", [r for r in rows if not r["shared"]])
    summarize("combined", rows)
    print("wall_span_us=" + str(rows[-1]["finish_us"] - rows[0]["due_us"]),
          "decode_convert_cpu_us=" + str(sum(r["cpu_us"] for r in rows)),
          "pcm_clock=projected speaker=NOT_RUN panel=NOT_RUN VCS=NOT_RUN")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
