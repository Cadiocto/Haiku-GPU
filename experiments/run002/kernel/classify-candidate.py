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


def _joined(lines):
    """Check duplication and ordering on a terminal V1..V4 diagnostic.

    Never issues a hardware verdict. R17's historical PASS path is separate.
    """
    if len(lines) != 6:
        raise ValueError("expected six terminal records")
    v1, v2, v3, v4, scan, result = lines
    wire = runpy.run_path(Path(__file__).resolve().parents[1] /
                          'boot/verify-guest-report-bcs0.py')
    if not wire["V1"].fullmatch(v1) or not FULL.fullmatch(result):
        raise ValueError("malformed terminal V1 or ledger")
    embedded = " ".join("v1_" + item for item in v1.split()[2:])
    prefix = "platform_v2=valid version=2 size=112 reserved=0/0 " + embedded + " "
    if not v2.startswith(prefix):
        raise ValueError("V1/V2 mismatch")
    tail = v2[len(prefix):]
    if not re.fullmatch(
            r"first_failure=[A-Z0-9_]+ failure_stage=[a-z0-9_]+ native_status=-?\d+ "
            r"cleanup_status=(NOT_REPORTED|OK|FAILED) cleanup_native_status=-?\d+ "
            r"dma_transition=(NOT_STARTED|ATTEMPTED|ACTIVE|RESTORED|QUARANTINED) "
            r"gpu_submission=(NONE|PUBLISHED|UNCERTAIN|RETIRED) "
            r"verification=(NONE|PARTIAL|COMPLETE) outcome=" + result.split()[0].split("=")[1], tail):
        raise ValueError("inconsistent terminal V2")
    reported = int("cleanup_status=NOT_REPORTED " not in tail)
    if v3 != f"platform_v3=valid version=3 size=128 cleanup_reported={reported} reserved=0 " + tail:
        raise ValueError("V2/V3 mismatch")
    if not re.fullmatch(
            r"cache_policy_v4=valid version=4 size=248 reason=[a-z0-9_]+ stage=[a-z0-9_]+ item=[a-z0-9_]+ "
            r"valid_flags=[0-9a-f]{8} native_status=-?\d+ map_mocs_pat_status=-?\d+ map_l3cc_status=-?\d+ "
            r"owner_state=[0-2] sample_stability=[0-2] selected_pat=\d+ vm_mocs_pat_state=\d+ vm_l3cc_state=\d+ "
            r"sample0_mocs3=[0-9a-f]{8} sample1_mocs3=[0-9a-f]{8} "
            r"sample0_pat=(?:[0-9a-f]{8}/){3}[0-9a-f]{8} sample1_pat=(?:[0-9a-f]{8}/){3}[0-9a-f]{8} "
            r"sample0_l3_pair=[0-9a-f]{8} sample1_l3_pair=[0-9a-f]{8} "
            r"cleanup_status=-?\d+ cleanup_first_error=-?\d+", v4):
        raise ValueError("invalid terminal V4")
    if not re.fullmatch(r"scanout_detail_v1=valid version=1 cause="
                        r"(none|writer|unknown_alias|ownership_lost|read_error|changed|unavailable)", scan):
        raise ValueError("invalid scanout extension")
    return [dict(item.split("=") for item in row.split()) for row in lines]


def late93(report):
    """Recognize the archived standalone refusal only, with no boot wrapper."""
    if any(ord(c) < 32 and c != "\n" for c in report):
        raise ValueError("control character in late record")
    v1, v2, _, cache, scan, result = _joined(_bounded_ascii(report))

    def expect(fields, **expected):
        if any(fields[k] != str(value) for k, value in expected.items()):
            raise ValueError("outside the pre-submit refusal profile")

    expect(v1, modules="7f", live_usb=1, phase="engine_restore", engine_mask="17",
           failed_engine=0, parked=1, domain_restored=0, picture="equal",
           prior_aw=2, selected_aw=2, format_known=1)
    if any(int(v1[k], 16) in (0, UINT64_MAX) for k in ("cap", "ecap")):
        raise ValueError("invalid capabilities")
    expect(v2, first_failure="MEMORY_POLICY_REJECTED", failure_stage="acquire_policy",
           native_status=-2147483633, cleanup_status="OK", cleanup_native_status=0,
           dma_transition="NOT_STARTED", gpu_submission="NONE", verification="NONE", outcome="BLOCKED")
    expect(cache, reason="none", stage="none", item="none", valid_flags="0001ffff",
           native_status=0, map_mocs_pat_status=0, map_l3cc_status=0, owner_state=1,
           sample_stability=1, selected_pat=3, vm_mocs_pat_state=UINT32_MAX,
           vm_l3cc_state=UINT32_MAX, cleanup_status=0, cleanup_first_error=INT32_MIN)
    for i in (0, 1):
        for name, value in (("mocs3", "00000005"), ("l3_pair", "00100030"),
                            ("pat", "00000003/00000001/00000002/00000000")):
            if cache[f"sample{i}_{name}"] != value:
                raise ValueError("unexpected cache sample")
    expect(scan, cause="none")
    expect(result, candidate_execution="BLOCKED", startup=0, teardown=0, copy_status=1,
           copy_result=1, color_fill_status=1, color_fill_result=1, submitted_mask=0, verified_mask=0)
    if not 0 < int(result["elapsed_us"]) <= UINT64_MAX:
        raise ValueError("invalid duration")
    return "BLOCKED elapsed_us=" + result["elapsed_us"] + " pre_submit=1 cause=UNKNOWN"


def validate_capture(lines):
    """TL03 completion certifies a recorded report, never a successful GPU job."""
    if any(r.startswith(("candidate_wait=", "candidate_report=INVALID", "candidate_early_write="))
           for r in lines):
        raise ValueError("incomplete or invalid capture")
    stages = [r for r in lines if r.startswith("capture_stage=")]
    bound = stages == ["capture_stage=final early=recorded session=v1"]
    sessions = [r for r in lines if r.startswith("candidate_session")]
    if bound:
        if len(sessions) != 1 or not re.fullmatch("candidate_session_v1=[a-f0-9]{32}", sessions[0]):
            raise ValueError("missing or malformed kernel session")
        sid = sessions[0].split("=")[1]
        if sid[:16] == sid[16:] or {sid[:16], sid[16:]} & {"0"*16, "f"*16}:
            raise ValueError("invalid kernel session")
    elif sessions:
        raise ValueError("unscoped kernel session")
    if not stages:
        if any(r.startswith(("candidate_ioctl=", "candidate_retry=")) for r in lines):
            raise ValueError("unscoped ioctl failures")
        return
    if ((not bound and stages != ["capture_stage=final early=recorded"]) or len(lines) < 12
            or lines[-4:] != [stages[0], "n150_report_exit=0", "candidate_report_exit=0", "capture=complete"]
            or [r for r in lines if r.startswith(("n150_report_exit=", "candidate_report_exit=", "capture="))]
            != lines[-3:] or [r for r in lines if r.startswith("pci_8086_46d4_1e50_8039=")] != [EXACT]):
        raise ValueError("incomplete or mixed epoch")
    records = lines[-10:-4]
    _, status, _, cache, scan, job = _joined(records)
    submitted = int(job["submitted_mask"])
    verified = int(job["verified_mask"])
    result = job["candidate_execution"]
    if (submitted not in (0, 3) or verified & ~submitted
            or (submitted and status["dma_transition"] == "NOT_STARTED")
            or (result == "BLOCKED" and (submitted or status["gpu_submission"] != "NONE"))
            or (status["gpu_submission"] in ("RETIRED", "PUBLISHED")) != bool(submitted)
            or status["verification"] != ("COMPLETE" if verified == 3 else "PARTIAL" if verified else "NONE")
            or (int(job["teardown"]) != 0) != (status["cleanup_status"] == "FAILED")
            or (status["cleanup_status"] == "OK") != (int(status["cleanup_native_status"]) == 0)
            or (status["first_failure"] == "NONE") != (result == "HARDWARE_PASSED")
            or (status["native_status"] == "0") != (status["first_failure"] == "NONE")
            or int(cache["valid_flags"], 16) & ~0x1ffff):
        raise ValueError("contradictory terminal status")
    if result == "HARDWARE_PASSED" and (
            verified != 3 or scan["cause"] != "none" or cache["reason"] != "none"
            or status["dma_transition"] != "RESTORED" or status["v1_picture"] != "equal"):
        raise ValueError("unsupported pass claim")
    observation = lines[-11]
    outcome = records[-1].split()[0].split("=")[1]
    details = re.fullmatch(r"candidate_observation=bounded first=(NOT_RUN|RUNNING|" + outcome
                           + r") samples=([1-9]\d?) saw_running=([01]) last=" + outcome + " end=terminal", observation)
    if (not details or int(details[2]) > 65 or (details[1] == outcome) != (details[2] == "1")
            or (details[1] == "RUNNING" and details[3] != "1")
            or (details[1] == outcome and details[3] != "0")):
        raise ValueError("observation and terminal result differ")
    # The first idle join may fail while RUNNING starts. Only a proven
    # state change on the same descriptor permits one discarded join.
    prefix = lines[:-11]
    if prefix[-1] == "candidate_retry=state_changed":
        if " first=NOT_RUN " not in observation:
            raise ValueError("invalid transition marker")
        prefix = prefix[:-1]
        after = "v5"
        while prefix and prefix[-1].startswith("candidate_ioctl="):
            err = re.fullmatch(r"candidate_ioctl=(v[1-4]) errno=-?\d{1,10}", prefix[-1])
            if not err or err[1] >= after:
                raise ValueError("invalid discarded sample error")
            after = err[1]
            prefix = prefix[:-1]
    if bound:
        if not prefix or prefix[-1] != sessions[0]:
            raise ValueError("misplaced kernel session")
        prefix = prefix[:-1]
    if not prefix or not prefix[-1].startswith("probe_only ") or any(
            r.startswith(("candidate_", "platform_v", "cache_policy_v4=", "scanout_detail_v1="))
            for r in prefix):
        raise ValueError("unexpected duplicate observation")


def validate_session_bundle(report, early, route):
    """Check that the three saved files belong together. No GPU verdict."""
    if any(not text.endswith("\n") or re.search(r"[^ -~\n]", text)
           for text in (report, early, route)):
        raise ValueError("truncated capture or invalid character")
    main, begin, trace = map(_bounded_ascii, (report, early, route))
    validate_capture(main)
    if _one(main, "capture_stage=") != "capture_stage=final early=recorded session=v1":
        raise ValueError("expected a session-bound terminal capture")
    sid = _one(main, "candidate_session_v1=")
    first = _one(main, "candidate_observation=").split()[1].partition("=")[2]
    first = first if first in ("NOT_RUN", "RUNNING") else "terminal"
    if begin != ["capture_stage=early", "n150_report_exit=0", *main[:main.index(sid)],
                 sid, "candidate_early=" + first]:
        raise ValueError("EARLY does not match the probe, session and first observation")
    if (trace[:2] != ["format=renku_route_3", "scope=observations_only"]
            or _one(trace, "candidate_session") != sid
            or _one(trace, "syslog=") != "syslog=readable"
            or _one(trace, "syslog_scope=") != "syslog_scope=current_session"
            or _one(trace, "route_capture=") != "route_capture=complete"
            or trace[-2:] != ["route_capture=complete", "route_context=end"]
            or _one(trace, "windows_marker=") != "windows_marker=seen"
            or _one(trace, "final_marker=") != "final_marker=seen"):
        raise ValueError("incomplete ROUTE or different session")
    fields = dict(word.split("=") for word in _one(main, "candidate_execution=").split())
    outcome = {"BLOCKED": 1, "HARDWARE_PASSED": 3, "FAILED": 4,
               "QUARANTINED": 5}[fields["candidate_execution"]]
    final = ("final outcome={outcome} startup={startup} teardown={teardown} elapsed_us={elapsed_us} "
             "submitted={submitted_mask} verified={verified_mask} copy={copy_status}/{copy_result} "
             "fill={color_fill_status}/{color_fill_result}").format(outcome=outcome, **fields)
    returned = _one(trace, "route=exercise_return")
    status = re.fullmatch(r"route=exercise_return status=(0|-[1-9][0-9]{0,9})", returned)
    marker = "ok" if outcome == 3 else "nonzero"
    if (not status or int(status[1]) < INT32_MIN or (status[1] == "0") != (outcome == 3)
            or _one(trace, "exercise_return_marker=") != "exercise_return_marker=" + marker
            or _one(trace, "route=exercise_enter") != "route=exercise_enter"):
        raise ValueError("inconsistent attempt markers")
    if _one(trace, "final ") != final:
        raise ValueError("ROUTE and candidate results differ")
    status = dict(word.split("=") for word in _one(main, "platform_v3=").split())
    stage = "failure_stage={failure_stage} first_failure={first_failure}".format(**status)
    if _one(trace, "failure_stage=") != stage:
        raise ValueError("ROUTE and candidate failure stages differ")
    grant = re.fullmatch(r"grant source=(kernel|none) allocation=([a-z_]+) inventory=(\d+) "
                         r"eligible=(\d+) pages=([07]) ranges=([0-8])", _one(trace, "grant "))
    ranges = [s for s in trace if s.startswith("range ")]
    windows = _one(trace, "windows ")
    if (not grant or int(grant[6]) != len(ranges) or f" tried={len(ranges)} " not in windows
            or any(not row.startswith(f"range ordinal={i} index=") for i, row in enumerate(ranges, 1))
            or fields["submitted_mask"] == "3" and grant.group(1, 2, 5) != ("kernel", "issued", "7")):
        raise ValueError("incomplete allocation records")
    _one(trace, "prepare ")
    _one(trace, "timing ")


def classify(report):
    lines = _bounded_ascii(report)
    validate_capture(lines)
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
    parser.add_argument("--late93", action="store_true", help="standalone pre-submit refusal, no boot trailer")
    parser.add_argument("--early", type=Path, help="check the EARLY and ROUTE session binding")
    parser.add_argument("--route", type=Path, help="requires --early, verifies text consistency only")
    args = parser.parse_args()
    try:
        with args.report.open("rb") as stream:
            data = stream.read(MAX_REPORT_BYTES + 1)
        if len(data) > MAX_REPORT_BYTES:
            raise ValueError("report exceeds bound")
        report_text = data.decode("ascii")
        if args.early or args.route:
            if not args.early or not args.route or args.late93:
                raise ValueError("use --early and --route together for current captures")
            with args.early.open("rb") as first, args.route.open("rb") as last:
                validate_session_bundle(report_text, first.read(MAX_REPORT_BYTES+1).decode("ascii"),
                                        last.read(MAX_REPORT_BYTES+1).decode("ascii"))
            print("session=matched (text consistency only, no hardware verdict)")
        else:
            print("candidate_ledger=" + (late93 if args.late93 else classify)(report_text) + " (text consistency only)")
    except (OSError, UnicodeDecodeError, ValueError) as err:
        parser.exit(2, f"invalid candidate ledger: {err}\n")
