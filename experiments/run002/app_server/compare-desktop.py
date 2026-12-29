#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare equal BView and CPU bitmap scenes, with independent app_server receipts."""
import argparse
import json
from pathlib import Path
import re
import sys


def require(ok, message):
    if not ok:
        raise ValueError(message)


def fields(line, names, strings=()):
    parts = line.split()
    keys = names.split()
    require(len(keys) == len(parts), "incomplete record " + line[:60])
    data = {}
    for part, key in zip(parts, keys):
        name, sep, value = part.partition("=")
        require(sep and name == key and value, "bad field " + part)
        if key in strings:
            data[key] = value
        else:
            require(re.fullmatch(r"-?\d{1,20}", value), "bad integer " + part)
            data[key] = int(value)
            require(-1 <= data[key] < 2**64, "out of range " + part)
    return data


def distribution(values):
    ordered = sorted(values)
    require(ordered, "no samples")
    return {"p" + str(p): ordered[(len(ordered) * p + 99) // 100 - 1] for p in (50, 95, 99)}


def streak(flags):
    best = current = 0
    for value in flags:
        current = current + 1 if value else 0
        best = max(best, current)
    return best


def percent(work, duration):
    return None if work == -1 else round(100 * work / duration, 3)


def run(text, route):
    rows = [s for s in text.splitlines() if s.startswith("TL18_")]
    require(len(rows) >= 3 and rows[0].startswith("TL18_RUN ")
            and rows[-1].startswith("TL18_DONE "), "missing run or aborted scene")
    meta = fields(rows[0][9:], "route w h count period_us", ("route",))
    tail = fields(rows[-1][10:], "app_cpu_us server_cpu_us bad_rgb moves scanout", ("scanout",))
    w, h, count, period = (meta[k] for k in ("w", "h", "count", "period_us"))
    require(meta["route"] == route and (w, h) in ((1920, 1200), (960, 640))
            and 480 <= count <= 4096 and count % 8 == 0 and 1000 <= period <= 100000
            and len(rows) == count + 2, "wrong workload")
    require(tail["bad_rgb"] == 0 and tail["scanout"] == "UNMEASURED"
            and tail["moves"] == (count if w == 960 else 0), "failed final image or motion")
    steps = []
    sizes = {"copy": (w - 1) * (h - 1), "fill": 256 * 128, "batch": 379 * 32 + (w - 37) * 48}
    for i, line in enumerate(rows[1:-1]):
        require(line.startswith("TL18_STEP "), "non-sample within run")
        step = fields(line[10:], "n op pixels start_us end_us", ("op",))
        kind = ("copy", "fill", "copy", "batch")[i % 4]
        require(step["n"] == i and step["op"] == kind and step["pixels"] == sizes[kind]
                and 0 <= step["start_us"] <= step["end_us"]
                and (not steps or step["start_us"] >= steps[-1]["end_us"]), f"invalid step {i}")
        steps.append(step)
    span = steps[-1]["end_us"] - steps[0]["start_us"]
    require(span > 0, "empty span")
    work = [s["end_us"] - s["start_us"] for s in steps]
    gaps = [b["end_us"] - a["end_us"] for a, b in zip(steps, steps[1:])]
    late = [2 * gap > 3 * period for gap in gaps]
    return steps, dict(meta, duration_us=span, sync_us=distribution(work),
                       op_us={kind: distribution([lat for s, lat in zip(steps, work)
                                                 if s["op"] == kind]) for kind in sizes},
                       return_gap_us=distribution(gaps), over_period=sum(v > period for v in work),
                       gaps_over_1_5_periods=sum(late), longest_gap_streak=streak(late),
                       app_cpu_pct_one_core=percent(tail["app_cpu_us"], span),
                       server_cpu_pct_one_core=percent(tail["server_cpu_us"], span),
                       final_rgb_checked=w*h, moves=tail["moves"])


COUNTERS = ("gen client src dst submit complete ctl exec verified fill copy batch pixels "
            "upload_B read_B commit_B requests declined invalid offline failed")


def snapshots(text, start, end, period):
    # Records are emitted serially by the same compositor callback.
    # Require consistent command counters across the snapshot and timestamp.
    timing = frame = queued = latency = None
    samples = []
    for line in text.splitlines():
        if "app_server TL16 batches=" in line:
            timing = line.split("app_server TL16 ", 1)[1]
            frame = queued = latency = None
        elif "app_server TL16 queue_total " in line:
            queued = line.split("app_server TL16 queue_total ", 1)[1]
        elif "app_server TL18 frame_timing " in line:
            latency = line.split("app_server TL18 frame_timing ", 1)[1]
        elif "app_server TL18 frame_total " in line:
            frame = line.split("app_server TL18 frame_total ", 1)[1]
        elif "app_server TL18 frame_clock " in line:
            clock = fields(line.split("app_server TL18 frame_clock ", 1)[1], "at_us angle requests complete")
            when = clock["at_us"]
            if start <= when <= end:
                require(timing and frame and queued and latency, "orphan snapshot")
                v = fields(frame, COUNTERS)
                q = fields(queued, "ioctl blt verified_px cpu_px failed upload_B read_B reused_B "
                           "scrolls cached_px cpu_scroll_px dropped_scrolls")
                lat = fields(latency, "sampled total_us n p50_us p95_us p99_us max_us")
                require(all(x >= 0 for x in q.values()) and all(x >= 0 for x in lat.values())
                        and lat["sampled"] == v["verified"] and lat["n"] == min(v["verified"], 120)
                        and lat["p50_us"] <= lat["p95_us"] <= lat["p99_us"] <= lat["max_us"]
                        <= lat["total_us"], "inconsistent transfer timing")
                t = fields(timing, "batches return_us main_cpu_total_us mode_us wake_to_return_us "
                           "damage_n damage_to_return95_us gap95_us work_us wait_us retrace timeout "
                           "other over long_gaps", ("wake_to_return_us",))
                wake = [int(n) for n in t["wake_to_return_us"].split("/")]
                require(t["batches"] == 120 and t["mode_us"] == period and 0 <= t["return_us"] <= when
                        and len(wake) == 4 and wake == sorted(wake) and min(wake) >= 0
                        and t["retrace"] + t["timeout"] + t["other"] == 120
                        and clock["angle"] in (90, 270) and all(n >= 0 for n in v.values())
                        and v["requests"] == clock["requests"] == v["verified"] + v["declined"]
                        and v["complete"] == clock["complete"] == v["verified"]
                        and v["fill"] + v["copy"] + v["batch"] == v["verified"]
                        and v["commit_B"] == v["pixels"] * 4
                        and v["ctl"] >= v["exec"] >= v["verified"]
                        and (v["upload_B"] == v["read_B"] == v["verified"] * 9216000
                             or (v["read_B"] == v["commit_B"] and v["upload_B"] % 4 == 0
                                 and 4*v["copy"] <= v["upload_B"] <= v["read_B"] - 4*v["fill"])),
                        "inconsistent desktop counters")
                samples.append((clock, v, t, q, lat))
            timing = frame = queued = latency = None
    return samples


def receipts(text, steps, period):
    samples = snapshots(text, steps[0]["start_us"], steps[-1]["end_us"], period)
    if len(samples) < 2:
        return {"reports": len(samples), "verified_workload": False, "reason": "need two in-run snapshots"}
    clock, first, _, first_queue, first_latency = samples[0]
    last_time, last, _, last_queue, last_latency = samples[-1]
    ident = ("gen", "client", "src", "dst")
    for (prev, a, _, aq, al), (now, b, _, bq, bl) in zip(samples, samples[1:]):
        require(now["at_us"] > prev["at_us"] and now["angle"] == prev["angle"]
                and all(a[k] == b[k] for k in ident)
                and all(bq[k] >= aq[k] for k in aq) and bl["total_us"] >= al["total_us"]
                and all(b[k] >= a[k] for k in a if k not in ident), "desktop reset or changed binding")
    delta = {k: last[k] - first[k] for k in first if k not in ident}
    queue = {k: last_queue[k] - first_queue[k] for k in first_queue}
    # Each endpoint may bisect one Sync call. Bound expected work using
    # whole operations, then account for the two possible edge operations.
    lo, hi = clock["at_us"], last_time["at_us"]
    certain = [s for s in steps if s["start_us"] > lo and s["end_us"] < hi]
    edges = [s for s in steps if s["start_us"] <= lo <= s["end_us"]
             or s["start_us"] <= hi <= s["end_us"]]
    require(len(edges) <= 4, "ambiguous clock resolution")
    matches = False
    for mask in range(1 << len(edges)):
        group = certain + [s for i, s in enumerate(edges) if mask & (1 << i)]
        if (all(delta[k] == sum(s["op"] == k for s in group) for k in ("fill", "copy", "batch"))
                and delta["pixels"] == sum(s["pixels"] for s in group)
                and (delta["read_B"] == delta["upload_B"] == len(group) * 9216000
                     or (delta["read_B"] == delta["pixels"] * 4
                         and delta["upload_B"] == sum(4*s["pixels"] for s in group
                                                      if s["op"] == "copy")))):
            matches = True
    verified = bool(matches and all(first[k] for k in ident) and first["src"] != first["dst"]
                    and delta["verified"] >= 120 and delta["declined"] == delta["failed"] == 0
                    and delta["exec"] == delta["submit"] == delta["complete"]
                    and not any(delta[k] for k in ("invalid", "offline"))
                    and not queue["failed"])
    return {"reports": len(samples), "sampled_span_us": hi-lo, "angle": clock["angle"],
            "binding": {k: first[k] for k in ident}, "frame_control": delta,
            "verified_workload": verified,
            "tile_and_cpu_queue": queue,
            "verified_elapsed_us": last_latency["total_us"] - first_latency["total_us"],
            "frame_client_last_120_successes": [item[4] for item in samples],
            "compositor_120_return_batches": [item[2] for item in samples]}


def compare(cpu, view, cpu_log, view_log, strict=False):
    c_steps, c = run(cpu, "cpu_bitmap")
    v_steps, v = run(view, "view")
    require(all(c[k] == v[k] for k in ("w", "h", "count", "period_us")), "different workload or mode")
    a = receipts(cpu_log, c_steps, c["period_us"])
    b = receipts(view_log, v_steps, v["period_us"])
    if "angle" in a and "angle" in b:
        require(a["angle"] == b["angle"], "different rotation")
    isolated = bool(a.get("frame_control", {}).get("exec") == 0
                    and not a["tile_and_cpu_queue"]["blt"] and not a["tile_and_cpu_queue"]["verified_px"])
    if strict:
        require(isolated and b["verified_workload"], "missing isolated CPU and matching frame receipts")
    return {"cpu": c, "view": v, "cpu_server": a, "view_server": b,
            "cpu_no_frame_or_tile_blt_in_sampled_span": isolated,
            "view_minus_cpu_sync_us": {k: v["sync_us"][k]-c["sync_us"][k] for k in c["sync_us"]},
            "scope": "app_server frame receipts and Sync returns only, no scanout or independent engine proof"}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("cpu", "view", "cpu_log", "view_log"):
        cli.add_argument(name, type=Path)
    cli.add_argument("--require-receipts", action="store_true")
    args = cli.parse_args()
    try:
        sources = (path.read_text(errors="replace") for path in
                   (args.cpu, args.view, args.cpu_log, args.view_log))
        print(json.dumps(compare(*sources, strict=args.require_receipts), indent=2))
    except (ValueError, OSError) as exc:
        sys.exit(f"invalid desktop evidence: {exc}")
