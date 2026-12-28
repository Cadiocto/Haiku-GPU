#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check four host-generated reports. Never issue a hardware verdict."""
from itertools import product
from pathlib import Path
import hashlib
import runpy
import subprocess
import sys

if not __debug__:
    raise RuntimeError("Enable assertions")
build = "1c27f76876d6bebe95b9ebdfbf89f17232224695"
assert subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip() == build
fixture = "0123456789abcdef0123456789abcdef01234567"
sid = "0102030405060708090a0b0c0d0e0f10"
gt = Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(gt).hexdigest() == "6f094a7c350bf5da0ae8759a1cdc7dc73748c92083de27c73d3bbfd8e6fd97bc"
tools = runpy.run_path("tests/run002-probe-stack/test-route-tl10.py")
validate = tools["parser"]["validate_session_bundle"]
states = {"1": "BLOCKED", "3": "HARDWARE_PASSED", "4": "FAILED", "5": "QUARANTINED"}


def reject(bundle, expected=fixture):
    try:
        validate(*bundle, expected_build=expected)
    except ValueError:
        return
    raise AssertionError("contradictory capture accepted")


cases = {}
distinct = []
for number, block in enumerate(gt.decode("ascii").split("TL13_CASE ")[1:], start=1):
    row, = [line for line in block.splitlines() if line.startswith("TL14_GT ")]
    info = dict(pair.split("=") for pair in row.split()[1:])
    _, raw, main, early, route = tools["model_session"](block).data
    bundle = (main, early, route, raw)
    label = info["case"]
    assert label not in cases and all(sid in text for text in bundle)
    claim = states[info["outcome"]]
    assert validate(*bundle, expected_build=fixture) == claim
    reject(bundle, expected=build)
    cases[label] = bundle
    if label in ("control", "prior", "before_load", "after_load", "return7", "bad_copy", "bad_fill", "power"):
        # A unique synthetically numbered session for each of eight known outcomes.
        tagged = tuple(text.replace(sid, sid[:16] + f"{number:016x}") for text in bundle)
        assert validate(*tagged, expected_build=fixture) == claim
        distinct.append(tagged)

assert len(cases) == 23 and len(distinct) == 8
count = 0
for ids in product(range(len(distinct)), repeat=4):
    if len(set(ids)) == 1:
        continue
    reject(tuple(distinct[index][i] for i, index in enumerate(ids)))
    count += 1
assert count == 4088
print("PASS model only, 23/23 synthetic bundles refused for real BUILD and", count,
      "mixed-SID tuples refused across RUN002, EARLY, ROUTE, syslog")

# Give the checker no SID or BUILD hint of a mismatch. EARLY may legitimately
# be byte-identical across fixtures. Compare only genuinely different tuples.
base = cases["control"]
mixed = set()
for label, other in cases.items():
    if label in ("control", "no_valid"):
        continue
    assert "candidate_execution=HARDWARE_PASSED" not in other[0]
    for choice in product(*zip(base, other)):
        if choice not in (base, other):
            mixed.add(choice)
assert len(mixed) == 122
for bundle in mixed:
    reject(bundle)
print("PASS model only,", len(mixed), "unique contradictory same-SID tuples refused")

# Missing or duplicated frames in a full log can never confirm a complete claim.
log = base[-1].splitlines(keepends=True)
assert len(log) == 19 and all(line.count("n150_sid=") == 1 for line in log)
for i, line in enumerate(log):
    for replacement in ("", line + line):
        reject((*base[:3], "".join(log[:i] + [replacement] + log[i+1:])))
print("PASS model only,", len(log) * 2, "missing or duplicated log frames refused")
