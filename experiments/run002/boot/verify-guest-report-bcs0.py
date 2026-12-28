#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Strict validator for the QEMU/OVMF foreign-GPU BCS0 negative control."""
from pathlib import Path
import re
import sys

V1 = re.compile(
    r"platform_v1=valid version=1 modules=(?P<modules>[0-9a-f]{2}) "
    r"live_usb=(?P<live>[01]) phase=(?P<phase>[A-Za-z0-9_]+) "
    r"engine_mask=(?P<engines>[0-9a-f]{2}) failed_engine=(?P<failed>[0-5]) "
    r"parked=(?P<parked>[01]) domain_restored=(?P<restored>[01]) "
    r"picture=(?P<picture>not_checked|equal|changed_or_unreadable) "
    r"cap=(?P<cap>[0-9a-f]{16}) ecap=(?P<ecap>[0-9a-f]{16}) "
    r"prior_aw=(?P<prior>unknown|absent|1|2) "
    r"selected_aw=(?P<selected>unknown|absent|1|2) "
    r"format_known=(?P<format>[01])"
)
V2 = re.compile(
    r"platform_v2=valid version=2 size=112 reserved=0/0 "
    r"v1_modules=(?P<modules>[0-9a-f]{2}) v1_live_usb=(?P<live>[01]) "
    r"v1_phase=(?P<phase>[A-Za-z0-9_]+) v1_engine_mask=(?P<engines>[0-9a-f]{2}) "
    r"v1_failed_engine=(?P<failed>[0-5]) v1_parked=(?P<parked>[01]) "
    r"v1_domain_restored=(?P<restored>[01]) "
    r"v1_picture=(?P<picture>not_checked|equal|changed_or_unreadable) "
    r"v1_cap=(?P<cap>[0-9a-f]{16}) v1_ecap=(?P<ecap>[0-9a-f]{16}) "
    r"v1_prior_aw=(?P<prior>unknown|absent|1|2) "
    r"v1_selected_aw=(?P<selected>unknown|absent|1|2) "
    r"v1_format_known=(?P<format>[01]) "
    r"first_failure=(?P<first>NONE) failure_stage=(?P<stage>none) "
    r"native_status=(?P<native>0) "
    r"cleanup_status=(?P<cleanup>NOT_REPORTED|OK) "
    r"cleanup_native_status=(?P<cleanup_native>-2147483648|0) "
    r"dma_transition=(?P<dma>NOT_STARTED) gpu_submission=(?P<gpu>NONE) "
    r"verification=(?P<verification>NOT_RUN) outcome=(?P<outcome>NOT_RUN)"
)
V3 = re.compile(
    r"platform_v3=valid version=3 size=128 cleanup_reported=0 reserved=0 "
    r"first_failure=(?P<first>NONE) failure_stage=(?P<stage>none) "
    r"native_status=(?P<native>0) cleanup_status=(?P<cleanup>NOT_REPORTED) "
    r"cleanup_native_status=(?P<cleanup_native>-2147483648) "
    r"dma_transition=(?P<dma>NOT_STARTED) gpu_submission=(?P<gpu>NONE) "
    r"verification=(?P<verification>NOT_RUN) outcome=(?P<outcome>NOT_RUN)"
)
CANDIDATE = re.compile(
    r"candidate_execution=NOT_RUN startup=0 teardown=0 "
    r"copy_status=0 copy_result=0 color_fill_status=0 color_fill_result=0 "
    r"submitted_mask=0 verified_mask=0 elapsed_us=0"
)
V4_EMPTY = re.compile(
    r"cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none "
    r"valid_flags=00000000 native_status=0 "
    r"map_mocs_pat_status=-2147483648 map_l3cc_status=-2147483648 "
    r"owner_state=0 sample_stability=0 selected_pat=4294967295 "
    r"vm_mocs_pat_state=4294967295 vm_l3cc_state=4294967295 "
    r"sample0_mocs3=00000000 sample1_mocs3=00000000 "
    r"sample0_pat=00000000/00000000/00000000/00000000 "
    r"sample1_pat=00000000/00000000/00000000/00000000 "
    r"sample0_l3_pair=00000000 sample1_l3_pair=00000000 "
    r"cleanup_status=-2147483648 cleanup_first_error=-2147483648"
)

def one(lines, prefix, pattern):
    matches = [line for line in lines if line.startswith(prefix)]
    if len(matches) != 1:
        raise ValueError(f"{prefix}: expected exactly one record, found {len(matches)}")
    match = pattern.fullmatch(matches[0])
    if not match:
        raise ValueError(f"{prefix}: malformed record")
    return match

def verify(report: str, expected_build=None) -> bool:
    if not isinstance(report, str):
        raise ValueError("report is not text")
    raw = report.encode("ascii")
    if len(raw) > 16384:
        raise ValueError("report exceeds 16 KiB")
    if any(ord(c) < 32 and c != "\n" for c in report):
        raise ValueError("unexpected control character in guest capture")
    lines = report.splitlines()
    if expected_build is not None:
        if not re.fullmatch('[a-f0-9]{40}', expected_build) or expected_build == '0'*40:
            raise ValueError("invalid expected build")
        if len(lines) != 21 or lines[12] != "candidate_m2_v2=NOT_RUN build=" + expected_build:
            raise ValueError("missing or stale M2 client, or candidate activity on foreign VGA")
        del lines[12]
    if not lines or lines[0] != "RENKU-N150 RUN002 read-only report v5":
        raise ValueError("missing or unsupported report header")
    if lines[-1] != "capture=complete":
        raise ValueError("capture=complete must be the exact final record")
    if [line for line in lines if line.startswith("capture=")] != ["capture=complete"]:
        raise ValueError("missing, duplicate or failed capture marker")
    if lines[-3:-1] != ["n150_report_exit=0", "candidate_report_exit=0"]:
        raise ValueError("both read-only report utilities must exit zero exactly once")

    one(lines, "efi_boot_inventory=", re.compile(
        r"efi_boot_inventory=valid records=[1-9][0-9]* bytes=[1-9][0-9]* authority=none"))
    one(lines, "pci_8086_46d4_1e50_8039=", re.compile(
        r"pci_8086_46d4_1e50_8039=rejected source=pci\.bus_manager matches=0 revision=0"))
    one(lines, "dmar=", re.compile(
        r"dmar=unknown source=ACPICA stage=not_run status=0"))
    one(lines, "DRHD=", re.compile(
        r"DRHD=unknown RMRR=unknown address_bits=unknown"))
    one(lines, "firmware_scope_0000_00_02_0=", re.compile(
        r"firmware_scope_0000_00_02_0=unknown source=DMAR \(not an OS attachment\)"))
    one(lines, "vtd_snapshot=", re.compile(
        r"vtd_snapshot=unknown identity_dma_candidate=unknown"))
    one(lines, "boot_layout=", re.compile(
        r"boot_layout=unknown boot_area=unknown stride=0 active_scanout=unknown"))
    one(lines, "protected_dma_ranges=", re.compile(
        r"protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown "
        r"bcs_owner=unknown bcs_context_46d4=unknown"))
    one(lines, "ggtt_scanout_sample=", re.compile(
        r"ggtt_scanout_sample=not_run table_kib=0 pages=0 runs=0 \(not ownership\)"))
    # The CPU-only pin proof runs during probe even on foreign VGA.
    one(lines, "native_pin_selftest=", re.compile(
        r"native_pin_selftest=1 display_owner_module=1 display_owner_state=0 \(no GPU DMA\)"))
    one(lines, "probe_only ", re.compile(
        r"probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=2"))

    v1 = one(lines, "platform_v1=", V1)
    v2 = one(lines, "platform_v2=", V2)
    v3 = one(lines, "platform_v3=", V3)
    cache_lines = [line for line in lines if line.startswith("cache_policy_v4=")]
    if len(cache_lines) != 1:
        raise ValueError("expected exactly one cache-policy V4 record")
    if not V4_EMPTY.fullmatch(cache_lines[0]):
        raise ValueError("V4 is required in a newly built BCS0 candidate image")
    if any(v2.group(k) != val for k, val in v1.groupdict().items()):
        raise ValueError("platform v1 and v2 embedded snapshot disagree")
    if any(v3.group(k) != v2.group(k) for k in (
            "first", "stage", "native", "cleanup", "cleanup_native",
            "dma", "gpu", "verification", "outcome")):
        raise ValueError("platform v3 and v2 diagnostic snapshots disagree")
    if v1.group("modules") != "7f" or v1.group("live") != "1":
        raise ValueError("incomplete platform module inventory or non-USB boot")
    if (v1.group("phase") != "none"
            or v1.group("engines") != "00" or v1.group("failed") != "0"
            or v1.group("parked") != "0" or v1.group("restored") != "0"
            or v1.group("picture") != "not_checked" or v1.group("format") != "0"
            or v1.group("prior") != "unknown" or v1.group("selected") != "unknown"
            or int(v1.group("cap"), 16) or int(v1.group("ecap"), 16)):
        raise ValueError("unexpected owner or engine activity on foreign VGA")
    if v2.group("cleanup") == "NOT_REPORTED":
        if v2.group("cleanup_native") != "-2147483648":
            raise ValueError("NOT_REPORTED cleanup has a fabricated native status")
    elif v2.group("cleanup_native") != "0":
        raise ValueError("cleanup was not successful")
    if v2.group("dma") != "NOT_STARTED" or v2.group("gpu") != "NONE":
        raise ValueError("DMA transition or GPU command publication was observed")
    if v2.group("verification") != "NOT_RUN" or v2.group("outcome") != "NOT_RUN":
        raise ValueError("candidate is not a clean NOT_RUN")
    if v2.group("first") != "NONE" or v2.group("stage") != "none" or v2.group("native") != "0":
        raise ValueError("unexpected first failure")
    one(lines, "candidate_execution=", CANDIDATE)
    # One header, eleven probe records, three CLI records, two exits and a trailer.
    if len(lines) != 20:
        raise ValueError("extra, duplicate or incomplete capture")
    return True

def main(argv):
    if len(argv) not in (2, 3):
        print("usage: verify-guest-report-bcs0.py REPORT [M2_BUILD]", file=sys.stderr)
        return 64
    try:
        verify(Path(argv[1]).read_bytes().decode("ascii"), *argv[2:])
    except (OSError, UnicodeDecodeError, ValueError) as exc:
        print(f"BCS0_GUEST_REPORT=FAIL: {exc}", file=sys.stderr)
        return 1
    print("BCS0_GUEST_REPORT=PASS (OVMF USB, foreign VGA, strict NOT_RUN, 0/0)")
    return 0

if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
