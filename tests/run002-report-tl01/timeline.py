# SPDX-License-Identifier: MIT
"""Observe the unmodified candidate CLI on a virtual clock. No device I/O."""
import errno
import os
import subprocess
import sys

total = 0


def check(trigger, rc, *tokens, fixture='blocked', reads=16, views=4, scans=1, waits=14):
    global total
    env = dict(os.environ, N150_OBSERVE_LEDGER="1", N150_EARLY_FD="3",
               N150_TIME_CASE=trigger, N150_REPORT_CASE=fixture)
    env.pop("N150_ALLOW_LEGACY_REPORT", None)
    if trigger == "unconfirmed":
        env.pop("N150_OBSERVE_LEDGER")
    p = subprocess.run([sys.argv[1]], env=env, text=True, capture_output=True, timeout=5)
    text = p.stdout + p.stderr
    signature = f"TIMELINE opens=1 closes=1 boot={reads} views={views} scans={scans} waits={waits} "
    assert p.returncode == rc and signature in p.stderr, (trigger, rc, text)
    assert p.stderr.count("candidate_retry=state_changed") == int(trigger == "race"), text
    for token in tokens:
        assert token in text, (trigger, token, text)
    if rc and fixture == "post_ok":
        assert "HARDWARE_PASSED" not in text, (trigger, text)
    if rc == 2:
        assert "candidate_report=INVALID" in p.stderr and "capture=complete" not in text, text
    if trigger == "unconfirmed":
        assert "candidate_observation=" not in text and "t=0" in text
    elif not rc:
        assert p.stdout.count("candidate_execution=") == 1, text
        assert "elapsed_us=8009491" in p.stdout, text
        assert "t=14000000" in p.stderr, text
    print("PASS TL03 clock", trigger, fixture, "rc", rc, p.stderr.splitlines()[-1])
    total += 1


for fixture, result, submitted, verified in (
    ("blocked", "BLOCKED", 0, 0), ("post_ok", "HARDWARE_PASSED", 3, 3),
    ("post_fill", "FAILED", 3, 1), ("post_copy", "FAILED", 3, 2),
    ("post_uncertain", "QUARANTINED", 0, 0), ("post_published", "QUARANTINED", 3, 0),
):
    check("finish", 0, "EARLY candidate_early=NOT_RUN",
          f"first=NOT_RUN samples=15 saw_running=1 last={result} end=terminal",
          f"candidate_execution={result}", f"submitted_mask={submitted} verified_mask={verified}",
          fixture=fixture)
check("late93", 0, "candidate_execution=BLOCKED startup=0 teardown=0",
      "first_failure=MEMORY_POLICY_REJECTED failure_stage=acquire_policy native_status=-2147483633",
      "dma_transition=NOT_STARTED gpu_submission=NONE verification=NONE",
      "reason=none stage=none item=none valid_flags=0001ffff", "picture=equal",
      "submitted_mask=0 verified_mask=0 elapsed_us=8009491", fixture="post_ok")
check("unconfirmed", 0, "EARLY candidate_early=NOT_RUN", "candidate_execution=NOT_RUN",
      reads=1, scans=0, waits=0)
check("never", 4, "samples=6 saw_running=0 last=NOT_RUN end=window",
      "candidate_wait=incomplete reason=start_timeout", reads=7, scans=0, waits=5)
check("forever", 4, "samples=36 saw_running=1 last=RUNNING end=window",
      "candidate_wait=incomplete reason=completion_timeout", reads=36, views=0, scans=0, waits=35)
check("eintr", 0, "samples=16 saw_running=1 last=BLOCKED", reads=17, waits=15)
check("race", 0, f"candidate_ioctl=v2 errno={errno.EAGAIN}", "last=BLOCKED end=terminal",
      reads=17, views=8)
check("terminal_change", 2, "reason=snapshot_mismatch field=recheck", fixture="post_ok")
check("invalid_v4", 2, "reason=semantic field=v4", fixture="post_ok")
check("mismatch", 2, "reason=snapshot_mismatch field=v3_v4", fixture="post_ok")
check("cleanup_conflict", 2, "reason=semantic field=v3", "candidate_primary=v2",
      "first_failure=SCANOUT_REVALIDATION_FAILED")
check("full", 3, f"candidate_early_write=failed errno={errno.ENOSPC}", "last=BLOCKED")
check("missing", 2, "reason=unavailable", f"candidate_ioctl=v1 errno={errno.EBUSY}",
      f"candidate_ioctl=v2 errno={errno.EIO}", f"candidate_ioctl=v3 errno={errno.EFAULT}",
      f"candidate_ioctl=v4 errno={errno.ENOTTY}", scans=0)
for which, error in (("v1", errno.EBUSY), ("v2", errno.EIO), ("v3", errno.EFAULT),
                     ("v4", errno.ENOTTY), ("scanout", errno.EPERM), ("recheck", errno.EBADF)):
    check("lost_" + which, 2, "reason=partial", f"candidate_ioctl={which} errno={error}",
          fixture="post_ok", scans=int(which != "v4"))
for which, waits, marker in (
    ("rollback", 6, "reason=rollback"), ("bad_boot", 0, "candidate_early=invalid"),
    ("lost_boot", 1, f"candidate_ioctl=boot errno={errno.EIO}"),
    ("lost_first", 0, f"candidate_early=unavailable errno={errno.ENOTTY}"),
    ("signal_storm", 9, "reason=observation"), ("frozen", 64, "reason=observation"),
    ("backwards", 3, "reason=observation"), ("clock_error", 0, "reason=observation"),
):
    check(which, 2, marker, reads=(waits if which == "signal_storm" else waits+1),
          views=0, scans=0, waits=waits)
print("PASS", total, "TL03 candidate clock and join cases, host only")
