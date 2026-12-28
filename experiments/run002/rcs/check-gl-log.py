#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check all Mesa test records, including raw batch percentiles."""
import argparse
import re
from pathlib import Path


def check(lines, window):
    runs = []
    batches = []
    policies = []
    for line in lines:
        if line.startswith("GL batch="):
            match = re.fullmatch(r"GL batch=(\d+) frames=3 wall_us=(\d+)", line)
            if not match or int(match[1]) != len(batches)+1 or int(match[2]) == 0:
                raise ValueError("out-of-order or incomplete batch")
            batches.append(int(match[2]))
        if line.startswith("GL pipeline "):
            match = re.fullmatch(
                r"GL pipeline policy=(\w+) batches=64 wall_us=(\d+) process_cpu_us=(\d+) "
                r"pending_polls=(\d+) batch_us_p50=(\d+) p95=(\d+) p99=(\d+) physical_present=NOT_RUN", line)
            if not match or len(batches) != 64 or int(match[2]) < sum(batches) or int(match[3]) == 0:
                raise ValueError("invalid pipeline measurements")
            if [sorted(batches)[i] for i in [31, 60, 63]] != [int(match[i]) for i in [5, 6, 7]]:
                raise ValueError("percentiles do not match samples")
            policies.append(match[1])
            batches.clear()
        if line.startswith("GL EXCHANGE PASS "):
            match = re.fullmatch(
                r"GL EXCHANGE PASS frames=(\d+) slots=3 swaps=(\d+) quarter_turns=90/270 rgb=(\d+) "
                r"X11=(\d) source_readbacks=0 diagnostic_bytes=(\d+) native_rcs=NOT_RUN", line)
            if not match or match[1] != match[2] or int(match[5]) != int(match[3])*4:
                raise ValueError("invalid presentation or transfer count")
            runs.append(tuple(int(match[i]) for i in [1, 3, 4]))
    expected = [(96, 589824, 0), (192, 0, 0), (192, 0, 0)]
    if window:
        expected.append((96, 589824, 1))
    adapters = [line for line in lines if line.startswith("EGL ") and " Mesa driver=" in line]
    if (runs != expected or batches or policies != ["yield", "sleep100us"]
            or len(adapters) != len(expected)+1
            or not all("Mesa driver=swrast renderer=llvmpipe (" in line for line in adapters)
            or lines.count("UNSUPPORTED Iris, no native execution evidence") != 1
            or lines.count("PASS software renderer refused as Iris (77)") != 1):
        raise ValueError("run, adapter, or negative control missing")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("log", type=Path)
    parser.add_argument("--window", action="store_true")
    args = parser.parse_args()
    data = args.log.read_text().splitlines()
    check(data, args.window)
    for before, after in [
        ("driver=swrast", "driver=iris"), ("native_rcs=NOT_RUN", "native_rcs=PASS"),
        ("GL batch=2 ", "GL batch=1 "), ("batch_us_p50=", "batch_us_p50=999999"),
        ("policy=yield", "policy=sleep100us"), ("source_readbacks=0", "source_readbacks=1"),
        ("swaps=96", "swaps=97"), ("diagnostic_bytes=2359296", "diagnostic_bytes=0"),
    ]:
        try:
            check("\n".join(data).replace(before, after, 1).splitlines(), args.window)
        except ValueError:
            continue
        raise SystemExit("missed negative control "+before)
    print("PASS 128 batches, two polling policies, adapter, swaps, 8 negative controls")
