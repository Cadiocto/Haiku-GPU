#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
from pathlib import Path

root = Path(__file__).resolve().parents[1]
cli = (root / "experiments/run002/kernel/n150-candidate-report.cpp").read_text()
driver = (root / "experiments/run002/kernel/Run002ReportDriver.cpp").read_text()
state = (root / "experiments/run002/kernel/CandidateReportState.h").read_text()
result = (root / "experiments/run002/owner/CandidateBootResult.h").read_text()
evidence = (root / "experiments/run002/kernel/PlatformEvidence.h").read_text()

for token in (
    "RENKU_N150_READ_BOOT_RESULT", "RENKU_N150_READ_PLATFORM",
    "RENKU_N150_READ_PLATFORM_V2", "RENKU_N150_READ_PLATFORM_V3", "RENKU_N150_READ_PLATFORM_V4", "n150_validate_candidate_report_v4", "n150_validate_candidate_report_v3", "n150_same_platform_status_v3", "n150_validate_candidate_report",
    "haveResult", "haveV1", "haveV2", "haveV3", "haveV4", "platform_v1=valid", "platform_v3=valid",
    "platform_v2=valid", "cache_policy_v4=valid", "reason=%s", "map_mocs_pat_status=%", "sample0_mocs3=%08", "startup=%", "teardown=%",
    "submitted_mask=%", "verified_mask=%", "gpu_submission=%s",
    "verification=%s", "dma_transition=%s",
):
    assert token in cli, token
assert "platform_v1=unavailable" not in cli
assert "platform_v2=unavailable" not in cli
assert "cache_policy_v4=unavailable" in cli
assert "N150_ALLOW_LEGACY_REPORT" in cli
assert "return 5;" in cli  # explicit legacy image mode is never a full success
assert "!haveV3" in cli
assert "!haveV4" in cli
assert "return r.outcome==N150_RUNNING ? 2 : 0;" not in cli
assert "return result.outcome==N150_RUNNING ? 4" in cli or "result.outcome==N150_RUNNING" in cli

assert "Missing exercise state is an error" not in driver
assert "found==B_ENTRY_NOT_FOUND" not in driver
assert "n150_valid_platform_status_v1" in driver
assert "n150_same_platform_status_v1" in driver
assert "n150_valid_platform_status_v2" in driver
assert "n150_merge_candidate_report" in driver
assert "readCandidateResult" in driver
assert "return status;" in driver

assert "n150_candidate_result_matches_platform_v2" in state
assert "n150_valid_clean_usb_not_run_report" in state
assert "n150_validate_candidate_report" in state
assert "case N150_NOT_RUN:" in result
assert "&& !r.elapsedUs" in result
assert "inline bool n150_valid_platform_status_v1" in evidence
assert "inline bool n150_same_platform_status_v1" in evidence
assert "static_assert(sizeof(n150_platform_status)==64" in evidence
assert "static_assert(sizeof(n150_platform_status_v2)==112" in evidence
assert "s.modules&~UINT32_C(0x7f)" in evidence
assert "s.liveBoot<=1" in evidence
assert "v1.modules==UINT32_C(0x7f)" in state
assert "v1.liveBoot==1" in state
assert "status==B_ENTRY_NOT_FOUND) continue;" in driver
print("PASS: strict candidate report requires boot result, v1 and v2 consistently")
