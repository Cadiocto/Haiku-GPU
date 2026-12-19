#!/usr/bin/env python3
"""Check consistency of the candidate ledger, not the authenticity of hardware."""
import argparse
from pathlib import Path
import re

FULL = re.compile(
    r"candidate_execution=(BLOCKED|HARDWARE_PASSED|FAILED|QUARANTINED)"
    r" startup=(-?\d+) teardown=(-?\d+) copy_status=(\d+) copy_result=(\d+)"
    r" color_fill_status=(\d+) color_fill_result=(\d+)"
    r" submitted_mask=(\d+) verified_mask=(\d+) elapsed_us=(\d+)"
)
EXACT = "pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0"

def classify(report):
    lines = report.splitlines()
    if not lines or lines[-1] != "capture=complete":
        raise ValueError("incomplete capture")
    rows = [x for x in lines if x.startswith("candidate_execution=")]
    if not rows:
        return "NOT_RUN"  # historical report, no separate execution ledger
    if len(rows) != 1:
        raise ValueError("duplicate candidate ledger")
    if rows[0] in ("candidate_execution=NOT_RUN", "candidate_execution=RUNNING"):
        return rows[0].split("=")[1]
    result = FULL.fullmatch(rows[0])
    if not result:
        raise ValueError("malformed candidate ledger")
    state, *values = result.groups()
    startup, teardown, copy, copy_result, fill, fill_result, submitted, verified, duration = map(int, values)
    if (submitted & ~3 or verified & ~submitted or
            verified & 1 and (copy, copy_result) != (8, 0) or
            verified & 2 and (fill, fill_result) != (8, 0)):
        raise ValueError("inconsistent submitted or verified mask")
    # Match n150_finish_outcome when a stopped or regressing clock yields zero.
    complete = startup == teardown == 0 and submitted == verified == 3 and duration > 0
    if state == "HARDWARE_PASSED":
        if not complete or lines.count(EXACT) != 1:
            raise ValueError("missing exact board, two completed jobs or clean teardown")
    if state == "BLOCKED" and (submitted or verified or teardown):
        raise ValueError("blocked ledger must be unpublished and clean")
    if state == "QUARANTINED" and not teardown:
        raise ValueError("quarantine without retained teardown")
    if state == "FAILED" and (teardown or complete):
        raise ValueError("failure contradicts terminal result")
    return state

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("report", type=Path)
    args = p.parse_args()
    try:
        with args.report.open("rb") as f:
            data=f.read(16385)
        if len(data)>16384:
            raise ValueError("report exceeds bound")
        print("candidate_ledger=" + classify(data.decode("ascii")) + " (consistency only)")
    except (OSError,ValueError) as err:
        p.exit(2, f"invalid candidate ledger: {err}\n")
