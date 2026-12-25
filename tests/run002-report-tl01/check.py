# SPDX-License-Identifier: MIT
"""Observe the production CLI's exit status and both output streams."""
import os
from pathlib import Path
import subprocess
import sys

base = Path("experiments/run002/kernel")
extension = "RENKU_N150_READ_SCANOUT" in (base / "PlatformEvidence.h").read_text()
cases = {
    "blocked": ("BLOCKED", "reason=quiesce_failed", "native_status=-6"),
    "cleanup": ("QUARANTINED", "startup=-1 teardown=-1", "native_status=-6", "cleanup_first_error=-1"),
    "legacy": ("BLOCKED", "reason=none", "valid_flags=00000000"),
    "stop_lost": ("BLOCKED", "first_failure=ROUTE_LEASE_LOST", "picture=equal", "submitted_mask=0 verified_mask=0"),
    "post_uncertain": ("QUARANTINED", "first_failure=GPU_SUBMISSION_UNCERTAIN",
                       "gpu_submission=UNCERTAIN", "submitted_mask=0 verified_mask=0"),
    "post_uncertain_lost": ("QUARANTINED", "first_failure=ROUTE_LEASE_LOST",
                            "gpu_submission=UNCERTAIN", "submitted_mask=0 verified_mask=0"),
    "post_published": ("QUARANTINED", "first_failure=GPU_RETIREMENT_UNCERTAIN",
                       "gpu_submission=PUBLISHED", "submitted_mask=3 verified_mask=0"),
    "post_published_lost": ("QUARANTINED", "first_failure=ROUTE_LEASE_LOST",
                            "gpu_submission=PUBLISHED", "submitted_mask=3 verified_mask=0"),
    "post_retired_cleanup": ("QUARANTINED", "first_failure=CLEANUP_FAILED",
                             "gpu_submission=RETIRED", "copy_status=11 copy_result=0 color_fill_status=11 color_fill_result=6",
                             "submitted_mask=3 verified_mask=0"),
    "post_drift": ("QUARANTINED", "sample_stability=2 selected_pat=3", "submitted_mask=0 verified_mask=0"),
    "post_ok": ("HARDWARE_PASSED", "submitted_mask=3 verified_mask=3", "phase=complete"),
    "post_panel": ("FAILED", "copy_status=8 copy_result=0 color_fill_status=8 color_fill_result=0", "submitted_mask=3 verified_mask=0"),
    "post_copy": ("FAILED", "copy_status=9 copy_result=6 color_fill_status=8 color_fill_result=0", "submitted_mask=3 verified_mask=2"),
    "post_fill": ("FAILED", "copy_status=8 copy_result=0 color_fill_status=9 color_fill_result=6", "submitted_mask=3 verified_mask=1"),
}
for op in ("copy", "fill"):
    cases[f"post_{op}_cleanup"] = (
        "QUARANTINED", "first_failure=GPU_DATA_MISMATCH", "native_status=-4 cleanup_status=FAILED",
        "cleanup_native_status=-1", "gpu_submission=RETIRED", *cases[f"post_{op}"][1:])
for name, first in (("prior_changed", "TREE_CHANGED"), ("prior_map", "TABLE_MAP_FAILED"),
                    ("prior_unmap", "TABLE_UNMAP_FAILED"), ("prior_null", "TABLE_MAP_NULL"),
                    ("prior_efi", "EFI_INVALID"), ("resume_failed", "CLEANUP_FAILED")):
    stage = "cleanup" if name == "resume_failed" else "prior_tree_recheck"
    cases[name] = ("QUARANTINED", "first_failure=" + first, "failure_stage=" + stage,
                   "reason=quiesce_failed", "cleanup_native_status=-1", "submitted_mask=0 verified_mask=0")
invalid = """1 2 3 4 5 6 7 8 no_bar no_vm0 no_vm1 no_map0 no_map1 no_view0 no_view1
prior_wrong prior_clean resume_status resume_stage resume_clean
sample0 wrong_phase wrong_picture wrong_stage wrong_startup copy_passed fill_passed bad_data lost_first_error
bad_copy_result bad_fill_result post_fake_drift post_wrong_phase post_no_dma post_no_submit post_bad_data post_one_bit post_stale_pat post_bad_pat post_bad_mocs
post_bad_l3 post_bad_owner post_no_sample1 post_mismatch_passed post_missing_bit post_mismatch_stage
post_uncertain_mixed post_uncertain_mask post_uncertain_data post_uncertain_stage post_uncertain_other
post_published_blocked post_published_half post_published_restored""".split()
if extension:
    for name, cause in (("writer", "writer"), ("alias", "unknown_alias"),
                        ("lost", "ownership_lost"), ("absent", "unavailable")):
        cases[name] = ("BLOCKED", "scanout_detail_v1=valid version=1 cause=" + cause)
    cases["blocked"] += ("cause=read_error",)
    cases["post_panel"] += ("cause=changed",)
    for name in ("stop_lost", "post_uncertain_lost", "post_published_lost"):
        cases[name] += ("cause=ownership_lost",)
    invalid += ["early_changed", "bad_detail", "bad_cause", "bad_writer", "post_pass_lost"]
cases.update(dict.fromkeys(invalid))
if len(sys.argv) > 2:
    cases = {sys.argv[2]: cases[sys.argv[2]]}
env = dict(os.environ)
env.pop("N150_OBSERVE_LEDGER", None)
env.pop("N150_ALLOW_LEGACY_REPORT", None)
failed = []
for name, tokens in cases.items():
    p = subprocess.run([sys.argv[1]], env=dict(env, N150_REPORT_CASE=name),
                       text=True, capture_output=True)
    expected = 0 if tokens else 2
    if tokens:
        ok = not p.stderr and all(s in p.stdout for s in ("candidate_execution=" + tokens[0], *tokens[1:]))
    else:
        ok = not p.stdout and "candidate_report=INVALID" in p.stderr
    ok = ok and p.returncode == expected and (name == "post_ok" or "HARDWARE_PASSED" not in p.stdout)
    print("PASS" if ok else "FAIL", "TL-REPORT", name, "cli_rc", p.returncode, "expected", expected)
    if not ok:
        failed.append(name)
        print(p.stdout, p.stderr)
if failed:
    sys.exit("Unexpected CLI behavior: " + ", ".join(failed))
