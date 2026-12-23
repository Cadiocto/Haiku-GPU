#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate candidate-ledger text consistency only, never hardware authenticity."""
import argparse
from pathlib import Path
import re
import runpy
import sys

MAX_REPORT_BYTES = 16384
UINT32_MAX = (1 << 32) - 1
UINT64_MAX = (1 << 64) - 1
INT32_MIN = -(1 << 31)
INT32_MAX = (1 << 31) - 1

FULL = re.compile(
    r"candidate_execution=(BLOCKED|HARDWARE_PASSED|FAILED|QUARANTINED)"
    r" startup=(-?\d+) teardown=(-?\d+) copy_status=(\d+) copy_result=(\d+)"
    r" color_fill_status=(\d+) color_fill_result=(\d+)"
    r" submitted_mask=(\d+) verified_mask=(\d+) elapsed_us=(\d+)",
    re.ASCII,
)
EXACT = "pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0"
PLATFORM_PASS = re.compile(
    r"platform_v2=loaded modules=7f live_usb=1 phase=complete "
    r"engine_mask=([0-9a-f]{2}) failed_engine=0 parked=1 domain_restored=1 picture=equal",
    re.ASCII,
)
WALK_PASS = re.compile(
    r"IGD CAP=([0-9a-f]{16}) ECAP=([0-9a-f]{16}) SAGAW=([0-9a-f]{2}) "
    r"MGAW=(\d+) prior_AW=(absent|1|2) selected_AW=([12])",
    re.ASCII,
)


def _bounded_ascii(report):
    if not isinstance(report, str):
        raise ValueError("report must be text")
    try:
        data = report.encode("ascii")
    except UnicodeEncodeError as exc:
        raise ValueError("report must be ASCII") from exc
    if len(data) > MAX_REPORT_BYTES:
        raise ValueError("report exceeds bound")
    return report.splitlines()


def _one(lines, prefix, required=True):
    rows = [line for line in lines if line.startswith(prefix)]
    if len(rows) > 1 or (required and len(rows) != 1):
        raise ValueError("duplicate or missing " + prefix.rstrip("="))
    return rows[0] if rows else None


def qualified_platform(lines):
    platform_line = _one(lines, "platform_v2=")
    walk_line = _one(lines, "IGD CAP=")
    board_rows = [line for line in lines if line.startswith("pci_8086_46d4_1e50_8039=")]
    if board_rows != [EXACT]:
        return False

    platform = PLATFORM_PASS.fullmatch(platform_line)
    walk = WALK_PASS.fullmatch(walk_line)
    if not platform or not walk:
        return False

    engines = int(platform.group(1), 16)
    # This profile always requires BCS0, RCS0 and VCS0. Optional VCS2/VECS0
    # are represented by bits 3/4. Any other bit is unsupported here.
    if engines & 0x07 != 0x07 or engines & ~0x1F:
        return False

    cap_hex, ecap_hex, reported_sagaw, reported_mgaw, prior_aw, selected_aw = walk.groups()
    cap = int(cap_hex, 16)
    ecap = int(ecap_hex, 16)
    if cap == UINT64_MAX or ecap == UINT64_MAX:
        return False

    nd = cap & 0x7
    if nd == 0x7:  # CAP.ND reserved encoding
        return False
    sagaw = (cap >> 8) & 0x1F
    mgaw = ((cap >> 16) & 0x3F) + 1
    # RUN002 consumes only legacy 3-level or 4-level second-level tables.
    if sagaw & ~0x06:
        return False
    if ((cap >> 54) & 0x3) != 0x3:  # read and write drain support
        return False
    if sagaw != int(reported_sagaw, 16) or mgaw != int(reported_mgaw) or mgaw < 39:
        return False

    # Legacy IOTLB register offset used by the pinned register lease:
    # ECAP.IRO * 16 + 8. Require it to fit the mapped 4 KiB register page.
    iotlb_offset = ((ecap >> 8) & 0x3FF) * 16 + 8
    if not 0xF8 <= iotlb_offset <= 0xFF8:
        return False

    preferred_aw = 1 if sagaw & 0x02 else 2 if sagaw & 0x04 else 0
    if preferred_aw != int(selected_aw):
        return False
    if prior_aw != "absent" and not (sagaw & (1 << int(prior_aw))):
        return False
    # Platform evidence must be internally coherent, not merely contain
    # the expected strings as substrings.
    return True


def classify(report):
    lines = _bounded_ascii(report)
    if not lines or lines[-1] != "capture=complete":
        raise ValueError("missing final capture marker")
    captures = [line for line in lines if line.startswith("capture=")]
    if captures != ["capture=complete"]:
        raise ValueError("duplicate or contradictory capture marker")

    rows = [line for line in lines if line.startswith("candidate_execution=")]
    current = any(line.startswith(("platform_v1=", "platform_v2=valid", "candidate_observation=",
                                   "candidate_report_exit=", "n150_report_exit=")) for line in lines)
    # R17 used the same probe label with the historical combined platform line.
    if any(line.startswith('probe_only ') for line in lines) and not any(
            line.startswith('platform_v2=loaded ') for line in lines):
        current = True
    if current and any(row.startswith("candidate_execution=HARDWARE_PASSED") for row in rows):
        raise ValueError("the historical pass validator cannot qualify CP37-D")
    if current and (not rows or any(row.startswith("candidate_execution=NOT_RUN") for row in rows)):
        diagnostic = runpy.run_path(Path(__file__).resolve().with_name("classify-report.py"))
        diagnostic["current_idle"](report, lines)
        return "NOT_RUN"
    if not rows:
        return "NOT_RUN"  # historical report without a separate execution ledger
    if len(rows) != 1:
        raise ValueError("duplicate candidate ledger")

    # Identity/platform rows are unique even when the outcome is not a pass.
    _one(lines, "pci_8086_46d4_1e50_8039=", required=False)
    _one(lines, "platform_v2=", required=False)
    _one(lines, "IGD CAP=", required=False)

    if rows[0] in ("candidate_execution=NOT_RUN", "candidate_execution=RUNNING"):
        return rows[0].split("=", 1)[1]

    match = FULL.fullmatch(rows[0])
    if not match:
        raise ValueError("malformed candidate ledger")
    state, *raw_values = match.groups()
    startup, teardown, copy, copy_result, fill, fill_result, submitted, verified, duration = map(int, raw_values)

    if not INT32_MIN <= startup <= INT32_MAX or not INT32_MIN <= teardown <= INT32_MAX:
        raise ValueError("native status outside signed 32-bit ABI")
    if any(v < 0 or v > UINT32_MAX for v in (copy, copy_result, fill, fill_result, submitted, verified)):
        raise ValueError("ledger value outside unsigned 32-bit ABI")
    if duration < 0 or duration > UINT64_MAX:
        raise ValueError("elapsed_us outside unsigned 64-bit ABI")
    if submitted & ~0x03 or verified & ~submitted:
        raise ValueError("inconsistent submitted or verified mask")
    # The candidate submits copy+fill as one pair or submits nothing.
    if submitted not in (0, 3):
        raise ValueError("partial pair publication is not a valid candidate outcome")
    if verified & 0x01:
        if (copy, copy_result) != (8, 0):
            raise ValueError("copy verified bit contradicts status/result")
    elif copy == 8 or copy_result == 0:
        raise ValueError("copy status/result claims success without verification")
    if verified & 0x02:
        if (fill, fill_result) != (8, 0):
            raise ValueError("fill verified bit contradicts status/result")
    elif fill == 8 or fill_result == 0:
        raise ValueError("fill status/result claims success without verification")
    if copy > 16 or fill > 16 or copy_result > 16 or fill_result > 16:
        raise ValueError("unknown job status/result encoding")

    successful_pair = (copy == fill == 8 and copy_result == fill_result == 0)
    if successful_pair and duration == 0:
        raise ValueError("a successful copy/fill pair cannot have zero elapsed time")
    complete = (startup == 0 and teardown == 0 and submitted == 3 and verified == 3
                and successful_pair and duration > 0)

    if state == "HARDWARE_PASSED":
        if not complete:
            raise ValueError("hardware pass requires two submitted, retired and verified jobs plus clean teardown")
        if not qualified_platform(lines):
            raise ValueError("missing consistent exact-board, module, engine, image or VT-d evidence")
    elif state == "BLOCKED":
        if submitted or verified or teardown:
            raise ValueError("blocked outcome must have no publication and clean teardown")
    elif state == "QUARANTINED":
        if teardown == 0:
            raise ValueError("quarantine requires retained/uncertain cleanup")
    elif state == "FAILED":
        if teardown != 0 or complete:
            raise ValueError("failed outcome contradicts cleanup or completed pass")

    return state


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    try:
        with args.report.open("rb") as stream:
            data = stream.read(MAX_REPORT_BYTES + 1)
        if len(data) > MAX_REPORT_BYTES:
            raise ValueError("report exceeds bound")
        report_text = data.decode("ascii")
        print("candidate_ledger=" + classify(report_text) + " (text consistency only)")
    except (OSError, UnicodeDecodeError, ValueError) as err:
        parser.exit(2, f"invalid candidate ledger: {err}\n")
