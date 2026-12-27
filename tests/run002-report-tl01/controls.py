#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reintroduce individual defects only in disposable source copies.

Each test must observe the original wrong CLI exit code and reject it (rc=1).
Build and sanitizer failures cannot satisfy this check.
"""
from pathlib import Path
import shutil
import subprocess
import tempfile

base = Path("experiments/run002")
suite = Path("tests/run002-report-tl01")
cache = base / "kernel/CachePolicyEvidence.h"
state = base / "kernel/CandidateReportState.h"
platform = base / "kernel/PlatformEvidence.h"
boot = base / "owner/CandidateBootResult.h"
# A pre-submit VERIFIED is rejected both by the stand-alone boot-result reader
# and by the merged paired-job check. Reproduce the old rule in both places.
premature = [
    (boot, "return (r.submitted&bit) && data==N150_EXEC_DATA_PASSED;",
     "return !(r.verified&bit) || data==N150_EXEC_DATA_PASSED;"),
    (state, "if (passed || mismatch) {", "if (result.submitted && (passed || mismatch)) {"),
]
# These controls deliberately reject a well-formed negative report.
reject_cleanup = [(platform, "s.outcome!=N150_REPORT_FAILED && !(s.outcome==N150_REPORT_QUARANTINED",
                   "s.outcome!=N150_REPORT_FAILED && !(false && s.outcome==N150_REPORT_QUARANTINED")]
false_rejections = {
    "prior_changed": [(state, "case N150_FAIL_TREE_CHANGED:", "")],
    "resume_failed": [(state, "&& report.cleanupStatus==report.nativeStatus)",
                       "&& report.cleanupStatus!=report.nativeStatus)")],
    "post_copy_cleanup": reject_cleanup,
    "post_fill_cleanup": reject_cleanup,
    "post_uncertain_lost": [(platform, "s.firstFailure!=expected && s.firstFailure!=N150_FAIL_ROUTE_LEASE_LOST",
                             "s.firstFailure!=expected")],
}
variants = {
    "3": [(cache, "!has(samples) || d.selectedPat>3", "d.selectedPat>3")],
    "4": [(cache, "if (has(CACHE_VALID_OWNER_CHECK) && !has(CACHE_VALID_EPOCH)) return false;", "")],
    "5": premature,
    "6": [(state, "if (terminal && !opened && cache.reason==CACHE_POLICY_NONE",
           "if (false && terminal && !opened && cache.reason==CACHE_POLICY_NONE")],
    "7": [(cache, "if (has(CACHE_VALID_BAR) && !has(CACHE_VALID_OWNER_CHECK)) return false;", "")],
    "8": premature,
    **false_rejections,
    "post_uncertain_data": [(state, "result.startup || result.copyResult!=1 || result.fillResult!=1",
                             "result.startup || result.fillResult!=1")],
    "post_uncertain_stage": [(platform, "s.verification!=N150_VERIFY_NONE || s.failureStage!=N150_FAIL_STAGE_DMA_TRANSITION",
                              "s.verification!=N150_VERIFY_NONE")],
    "post_published_blocked": [(state, "if (details.gpuSubmission==N150_GPU_PUBLISHED",
                                "if (false && details.gpuSubmission==N150_GPU_PUBLISHED")],
    "post_published_restored": [(platform, "|| s.dmaTransition!=N150_DMA_QUARANTINED", "")],
}
for name, changes in variants.items():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        for file in (cache, state, boot, base / "owner/CandidateSubmission.h", base / "CopyCheck.h", base / "kernel/FirstFailure.h",
                     platform,
                     base / "kernel/n150-candidate-report.cpp"):
            (root / file).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(file, root / file)
        shutil.copytree(suite, root / suite)
        for file, old, new in changes:
            path = root / file
            text = path.read_text()
            if text.count(old) != 1:
                raise RuntimeError(f"Control anchor changed in {file}: {old}")
            path.write_text(text.replace(old, new))
        result = subprocess.run(["bash", suite / "check.sh", name], cwd=root,
                                capture_output=True, text=True)
        wrong, expected = (2, 0) if name in false_rejections else (0, 2)
        signature = f"FAIL TL-REPORT {name} cli_rc {wrong} expected {expected}"
        if (result.returncode != 1 or signature not in result.stdout.splitlines()
                or (wrong == 2 and "candidate_report=INVALID" not in result.stdout)
                or result.stderr.strip() != f"Unexpected CLI behavior: {name}"):
            raise RuntimeError((name, result.returncode, result.stdout, result.stderr))
        print(f"PASS disposable defect {name}, {signature}, runner_rc={result.returncode}")
