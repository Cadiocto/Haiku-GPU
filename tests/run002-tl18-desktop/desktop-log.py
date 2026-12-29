# SPDX-License-Identifier: MIT
"""Synthetic app_server counters for the native BView workload on a host shim."""
from pathlib import Path
import runpy
import sys

module = runpy.run_path(sys.argv[1])
cpu = Path("cpu").read_text()
view = Path("view").read_text()
steps, meta = module["run"](view, "view")
assert meta["sync_us"] == {"p50": 500, "p95": 800, "p99": 800}
assert meta["longest_gap_streak"] == 0 and meta["app_cpu_pct_one_core"] > 0
assert module["streak"]([False, True, True, False, True]) == 2


def log(active, regions=False):
    lines = []
    for n in (120, 240, 360):
        at = steps[n-1]["end_us"] + 2000
        count = n if active else 0
        pixels = sum(s["pixels"] for s in steps[:count])
        lines.append(f"app_server TL16 batches=120 return_us={at-30} main_cpu_total_us={at//3} "
                     "mode_us=16667 wake_to_return_us=100/900/950/1000 damage_n=120 "
                     "damage_to_return95_us=950 gap95_us=16667 work_us=13000 wait_us=30000 "
                     "retrace=120 timeout=0 other=0 over=0 long_gaps=0")
        lines.append("app_server TL16 queue_total ioctl=0 blt=0 verified_px=0 cpu_px=0 failed=0 "
                     "upload_B=0 read_B=0 reused_B=0 scrolls=0 cached_px=0 cpu_scroll_px=0 dropped_scrolls=0")
        read = 4*pixels if regions else count*9216000
        upload = sum(4*s["pixels"] for s in steps[:count] if s["op"]=="copy") if regions else read
        lines.append("app_server TL18 frame_total gen=5 client=3 src=7 dst=8 "
                     f"submit={count} complete={count} ctl={count+1} exec={count} verified={count} "
                     f"fill={count//4} copy={count//2} batch={count//4} pixels={pixels} "
                     f"upload_B={upload} read_B={read} commit_B={4*pixels} "
                     f"requests={count} declined=0 invalid=0 offline=0 failed=0")
        us = 420 if active else 0
        lines.append(f"app_server TL18 frame_timing sampled={count} total_us={count*us} "
                     f"n={min(count,120)} p50_us={us} p95_us={us} p99_us={us} max_us={us}")
        lines.append(f"app_server TL18 frame_clock at_us={at} angle=90 requests={count} complete={count}")
    return "\n".join(lines)


cpu_log, view_log = log(False), log(True)
Path("cpu.log").write_text(cpu_log)
Path("view.log").write_text(view_log)
compare = module["compare"]
result = compare(cpu, view, cpu_log, view_log, True)
assert result["view_server"]["frame_control"]["verified"] == 240
assert result["view_minus_cpu_sync_us"]["p50"] == -150
assert not compare(cpu, view, "", "")["view_server"]["verified_workload"]
for broken in (view.replace("n=14 ", "n=13 ", 1), view.replace("bad_rgb=0", "bad_rgb=1"),
               view.replace("period_us=16667", "period_us=16500"), view[:-45]):
    try:
        compare(cpu, broken, cpu_log, view_log, True)
    except ValueError:
        pass
    else:
        raise AssertionError("bad workload accepted")
sparse = log(True, True)
delta = compare(cpu, view, cpu_log, sparse, True)["view_server"]["frame_control"]
assert 0 < delta["upload_B"] < delta["read_B"] == delta["commit_B"] < 240*9216000
for broken in ("", cpu_log, sparse.replace("upload_B=", "upload_B=1"),
               sparse.replace("read_B=", "read_B=1"), view_log.replace("client=3", "client=9", 1),
               view_log.replace("angle=90", "angle=270"), view_log.replace("commit_B=", "bad="),
               view_log.replace("copy=60", "copy=61", 1), view_log.replace("verified=120", "verified=0"),
               view_log.replace("retrace=120", "retrace=121"), view_log.replace("src=7", "src=8"),
               view_log.replace("failed=0", "failed=1", 2),
               view_log.replace("p50_us=420", "p50_us=490", 1),
               view_log.replace("sampled=240", "sampled=241", 1)):
    try:
        compare(cpu, view, cpu_log, broken, True)
    except ValueError:
        pass
    else:
        raise AssertionError("bad server telemetry accepted")
print(f"PASS mock sync and receipts {meta['w']}x{meta['h']} samples=480 negative=18 regional and full")
