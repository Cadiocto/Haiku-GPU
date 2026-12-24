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


def check(name, code, *tokens, legacy=False):
    global count
    env = dict(os.environ, N150_MOCK_CASE=name)
    env.pop("N150_ALLOW_LEGACY_REPORT", None)
    if legacy:
        env["N150_ALLOW_LEGACY_REPORT"] = "1"
    out = subprocess.run([sys.argv[1]], env=env, text=True, capture_output=True)
    assert out.returncode == code, (name, code, out.returncode, out.stdout, out.stderr)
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
    print("CLI", name, "legacy" if legacy else "strict", "exit", code)
    return out.stdout


clean = check(
    "not_run", 0,
    "candidate_execution=NOT_RUN startup=0 teardown=0",
    "cleanup_status=NOT_REPORTED",
    "gpu_submission=NONE verification=NOT_RUN",
    "platform_v3=valid version=3 size=128",
    "cache_policy_v4=valid version=4 size=248",
)
# Only the read-only probe prefix is historical, not the candidate report.
# This is a format check, not a guest boot or a qualification result.
prefix = (run / "evidence/R17-USB-QEMU.txt").read_text().split("probe_only ", 1)
probe = prefix[0] + "probe_only " + prefix[1].splitlines()[0] + "\n"
trailer = "n150_report_exit=0\ncandidate_report_exit=0\ncapture=complete\n"
assert verify(probe + clean + trailer)

check("open_error", 1)
for case in (
    "missing_boot", "missing_v1", "missing_v2", "invalid_v1", "v1_mismatch",
    "v2_reserved", "v2_reserved2", "v2_version", "v2_size", "boot_size",
    "v2_outcome", "publication", "unexpected_mask", "v3_no_presence",
    "v3_reserved", "v3_bad_version", "v3_missing", "v4_invalid",
    "v4_snapshot_mismatch",
):
    check(case, 2)

# A V4-less historical image may be inspected only with explicit opt-in.
# It remains an incomplete report with a distinct non-zero exit status.
strict_missing = check(
    "v4_missing", 2,
    "platform_v3=valid version=3 size=128",
    "cache_policy_v4=unavailable reason=ioctl_failed",
    "candidate_execution=NOT_RUN",
)
assert "candidate_report=INVALID v4_missing=1" in subprocess.run(
    [sys.argv[1]], env=dict(os.environ, N150_MOCK_CASE="v4_missing"),
    text=True, capture_output=True
).stderr
legacy = check(
    "v4_missing", 5,
    "platform_v3=valid version=3 size=128",
    "cache_policy_v4=unavailable reason=ioctl_failed",
    "diagnostic_profile=legacy_incomplete v4_required=1",
    legacy=True,
)
assert "cache_policy_v4=valid" not in legacy
check("running", 4, "candidate_execution=RUNNING")

first = "first_failure=TREE_CHANGED failure_stage=prior_tree_recheck"
for case, code, outcome, status in (
    ("prior_tree", 0, "BLOCKED",
     "native_status=-7 cleanup_status=OK cleanup_native_status=0"),
    ("cleanup", 0, "QUARANTINED",
     "native_status=-7 cleanup_status=FAILED cleanup_native_status=-8"),
    ("first_oom", 0, "BLOCKED",
     "native_status=-2147483648 cleanup_status=OK"),
    ("cleanup_oom", 2, "QUARANTINED",
     "native_status=-7 cleanup_status=FAILED cleanup_native_status=-2147483648"),
):
    text = check(
        case, code, first, "candidate_execution=" + outcome, status,
        "platform_v3=valid version=3 size=128", "cache_policy_v4=valid version=4 size=248",
        "gpu_submission=NONE",
    )
    if case == "cleanup_oom":
        assert "cleanup_reported=1" in text
        assert "platform_v2=valid" not in text and "platform_v3=valid" in text
    try:
        verify(probe + text + trailer)
    except ValueError:
        pass
    else:
        raise AssertionError("foreign-GPU control accepted " + case)

print(f"PASS {count}/{count} CLI processes and guest parser cross-check")
