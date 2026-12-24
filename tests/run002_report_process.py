#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the actual process exit code and stdout of the production CLI."""
import os
from pathlib import Path
import runpy
import subprocess
import sys

project = Path(__file__).resolve().parents[1]
run = project / "experiments/run002"
verify = runpy.run_path(run / "boot/verify-guest-report-bcs0.py")["verify"]
count = 0

def check(name, code, *tokens):
    global count
    out = subprocess.run([sys.argv[1]], env=dict(os.environ, N150_MOCK_CASE=name),
                         text=True, capture_output=True)
    assert out.returncode == code, (name, out.returncode, out.stdout, out.stderr)
    if tokens:
        assert out.stdout.count("submitted_mask=0 verified_mask=0") == 1, out
        assert out.stdout.count("candidate_execution=") == 1, out
        for token in tokens:
            assert token in out.stdout, (name, token, out.stdout)
    else:
        assert not out.stdout, out
        if code == 2:
            assert "candidate_report=INVALID" in out.stderr
    count += 1
    print("CLI", name, "exit", code, "masks", "0/0" if tokens else "no ledger")
    return out.stdout

clean = check("not_run", 0, "candidate_execution=NOT_RUN startup=0 teardown=0",
              "cleanup_status=NOT_REPORTED", "gpu_submission=NONE verification=NOT_RUN", "cache_policy_v4=valid")
# Only the read-only probe prefix is historical, not the candidate report.
# This is a format check, not a guest boot or a qualification result.
prefix = (run / "evidence/R17-USB-QEMU.txt").read_text().split("probe_only ", 1)
probe = prefix[0] + "probe_only " + prefix[1].splitlines()[0] + "\n"
trailer = "n150_report_exit=0\ncandidate_report_exit=0\ncapture=complete\n"
assert verify(probe + clean + trailer)
check("open_error", 1)
for case in ("missing_boot", "missing_v1", "missing_v2", "invalid_v1",
             "v1_mismatch", "v2_reserved", "v2_reserved2", "v2_version",
             "v2_size", "boot_size", "v2_outcome", "publication", "unexpected_mask",
             "v3_no_presence", "v3_reserved", "v3_bad_version", "v3_missing", "v4_invalid"):
    check(case, 2)
compat = check("v4_missing", 0, "candidate_execution=NOT_RUN startup=0 teardown=0",
               "cleanup_status=NOT_REPORTED", "gpu_submission=NONE verification=NOT_RUN",
               "cache_policy_v4=unavailable")
assert verify(probe + compat + trailer)
check("running", 4, "candidate_execution=RUNNING")
first = "first_failure=TREE_CHANGED failure_stage=prior_tree_recheck"
for case, code, outcome, status in (
        ("prior_tree", 0, "BLOCKED", "native_status=-7 cleanup_status=OK cleanup_native_status=0"),
        ("cleanup", 0, "QUARANTINED", "native_status=-7 cleanup_status=FAILED cleanup_native_status=-8"),
        ("first_oom", 0, "BLOCKED", "native_status=-2147483648 cleanup_status=OK"),
        ("cleanup_oom", 2, "QUARANTINED", "native_status=-7 cleanup_status=FAILED cleanup_native_status=-2147483648")):
    text = check(case, code, first, "candidate_execution=" + outcome, status, "gpu_submission=NONE")
    if case == "cleanup_oom":
        assert "cleanup_reported=1" in text and "platform_v2=valid" not in text
    try:
        verify(probe + text + trailer)
    except ValueError:
        pass
    else:
        raise AssertionError("foreign-GPU control accepted " + case)
print(f"PASS {count}/{count} CLI processes and guest parser cross-check")
