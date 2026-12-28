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


def validate_capture(lines, *, historical_tl14=False):
    """TL03 completion certifies a recorded report, never a successful GPU job."""
    if any(r.startswith(("candidate_wait=", "candidate_report=INVALID", "candidate_early_write="))
           for r in lines):
        raise ValueError("incomplete or invalid capture")
    stages = [r for r in lines if r.startswith("capture_stage=")]
    bound = stages == ["capture_stage=final early=recorded session=v1"]
    sessions = [r for r in lines if r.startswith("candidate_session")]
    telemetry = _one(lines, 'candidate_telemetry', required=False)
    if telemetry and not bound:
        raise ValueError("unscoped telemetry")
    if bound:
        if len(sessions) != 1 or not re.fullmatch("candidate_session_v1=[a-f0-9]{32}", sessions[0]):
            raise ValueError("missing or malformed kernel session")
        sid = sessions[0].split("=")[1]
        if sid[:16] == sid[16:] or {sid[:16], sid[16:]} & {"0"*16, "f"*16}:
            raise ValueError("invalid kernel session")
    elif sessions:
        raise ValueError("unscoped kernel session")
    if not bound and any(r.startswith("submission_v") for r in lines):
        raise ValueError("unscoped submission")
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
    terminal = _joined(records)
    _, status, _, cache, scan, job = terminal
    if bound:
        _terminal(*terminal)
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
    submission = _submission_row(lines, sid, job, status) if bound else None
    _require(telemetry or not submission or ' reason=gt_fault ' not in submission,
             'GT failure requires a versioned client')
    offset = -12 if submission else -11
    observation = lines[offset]
    outcome = records[-1].split()[0].split("=")[1]
    details = re.fullmatch(r"candidate_observation=bounded first=(NOT_RUN|RUNNING|" + outcome
                           + r") samples=([1-9]\d?) saw_running=([01]) last=" + outcome + " end=terminal"
                           + (" submission=v1" if submission else ""), observation)
    if (not details or int(details[2]) > 65 or (details[1] == outcome) != (details[2] == "1")
            or (details[1] == "RUNNING" and details[3] != "1")
            or (details[1] == outcome and details[3] != "0")):
        raise ValueError("observation and terminal result differ")
    # The first idle join may fail while RUNNING starts. Only a proven
    # state change on the same descriptor permits one discarded join.
    prefix = lines[:offset]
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
        if telemetry:
            _require(submission and prefix and prefix[-1] == telemetry, 'misplaced telemetry')
            _client_build(telemetry, sid, historical_tl14)
            prefix = prefix[:-1]
    if not prefix or not prefix[-1].startswith("probe_only ") or any(
            r.startswith(("candidate_", "platform_v", "cache_policy_v4=", "scanout_detail_v1="))
            for r in prefix):
        raise ValueError("unexpected duplicate observation")


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def _expect(fields, **expected):
    for key, value in expected.items():
        _require(fields[key] == str(value), "inconsistent " + key)


def _number(raw, limit=UINT32_MAX, lower=0):
    _require(len(raw) <= 20 and lower <= int(raw) <= limit and str(int(raw)) == raw,
             "invalid numeric field")
    return int(raw)


def _job_results(job):
    """Apply the same data/verification rules even without a userspace ledger."""
    state = job['candidate_execution']
    verified = _number(job['verified_mask'], 3)
    statuses = [_number(job[k+'_status'], 12) for k in ('copy', 'color_fill')]
    data = [_number(job[k+'_result'], 6) for k in ('copy', 'color_fill')]
    passed = 0
    for bit, status, result in zip((1, 2), statuses, data):
        if status == 8:
            _require(result == 0, "verified job with failed data check")
            passed |= bit
        elif status == 9:
            _require(result != 0, "mismatch with verified data")
        elif 1 <= status <= 5 or status == 12:
            _require(result == 1, "unexpected unexecuted data check")
    # Final panel failure can invalidate a previously verified pair.
    _require(verified == passed or (state == 'FAILED' and verified == 0 and passed == 3),
             "per-job and terminal verification differ")
    _require(state != 'FAILED' or verified != 3, 'failure with complete verification')
    if job['submitted_mask'] == '3':
        _require(job['startup'] == '0' and (set(statuses) <= {8, 9} or statuses in ([10, 10], [11, 11])),
                 "unpaired published jobs")
    else:
        _require(statuses[0] == statuses[1] and statuses[0] not in (6, 7, 8, 9),
                 "unpaired unpublished jobs")
    return statuses


def _terminal(v1, _v2, v3, cache, scan, job):
    """Match the current per-operation and retirement contract, including retained work."""
    state = job['candidate_execution']
    published = _number(job['submitted_mask'], 3)
    gpu = v3['gpu_submission']
    for fields, names in ((job, ('startup', 'teardown')), (v3, ('native_status', 'cleanup_native_status')),
                          (cache, ('native_status', 'cleanup_status', 'cleanup_first_error',
                                   'map_mocs_pat_status', 'map_l3cc_status'))):
        for name in names:
            _number(fields[name], INT32_MAX, INT32_MIN)
    _number(job['elapsed_us'], (1 << 63)-1)
    _require((job['teardown'] != '0') == (state == 'QUARANTINED')
             and (v3['failure_stage'] == 'none') == (state == 'HARDWARE_PASSED')
             and v3['dma_transition'] not in ('ACTIVE', 'ATTEMPTED'), "invalid terminal state")
    statuses = _job_results(job)
    if published:
        _require(gpu == ('PUBLISHED' if statuses == [10, 10] else 'RETIRED'), "retirement mismatch")
    else:
        _require(gpu == ('UNCERTAIN' if statuses[0] == 12 else 'NONE'), "publication mismatch")
    if gpu in ('PUBLISHED', 'UNCERTAIN') or v3['dma_transition'] == 'QUARANTINED':
        _expect(v3, outcome='QUARANTINED', dma_transition='QUARANTINED', verification='NONE')
    if state != 'HARDWARE_PASSED':
        return
    _expect(job, startup=0, teardown=0, submitted_mask=3, verified_mask=3)
    _expect(v1, modules='7f', live_usb=1, phase='complete', failed_engine=0, parked=1,
            domain_restored=1, picture='equal', format_known=1)
    _expect(v3, cleanup_reported=1, cleanup_status='OK', cleanup_native_status=0,
            gpu_submission='RETIRED', verification='COMPLETE', dma_transition='RESTORED')
    engines = int(v1['engine_mask'], 16)
    _require(engines & 7 == 7 and not engines & ~31, "unsupported engine profile")
    cap, ecap = int(v1['cap'], 16), int(v1['ecap'], 16)
    walks = (cap >> 8) & 6
    _require(cap != UINT64_MAX and cap & 7 != 7 and (cap >> 54) & 3 == 3
             and (cap >> 16) & 63 >= 38 and (cap >> 34) & 15 in (0, 1, 3)
             and ecap != UINT64_MAX and 0xf8 <= ((ecap >> 8) & 1023) * 16 + 8 <= 0xff8
             and walks and v1['selected_aw'] == ('1' if walks & 2 else '2')
             and (v1['prior_aw'] == 'absent' or
                  (v1['prior_aw'] in ('1', '2') and walks & (1 << int(v1['prior_aw'])))),
             "inconsistent VT-d capability or address width")
    _expect(scan, cause='none')
    _expect(cache, valid_flags='0001ffff', stage='none', reason='none', item='none',
            native_status=0, owner_state=1, sample_stability=1, selected_pat=3, cleanup_status=0,
            cleanup_first_error=INT32_MIN, map_mocs_pat_status=0, map_l3cc_status=0)
    for k in ('vm_l3cc_state', 'vm_mocs_pat_state'):
        _number(cache[k])
    for n in ('0', '1'):
        for name, value in (('mocs3', '00000005'), ('l3_pair', '00100030'),
                            ('pat', '00000003/00000001/00000002/00000000')):
            _require(cache['sample'+n+'_'+name] == value, 'inconsistent Gen12 sample')


def _match(pattern, line):
    m = re.fullmatch(pattern, line, re.ASCII)
    # This can also be an arbitrary damaged syslog record. Never echo it.
    _require(m, 'malformed diagnostic record')
    return m.groups()


def _data_checked(job):
    # CleanupPending can carry raw pixel observations. Only the per-job
    # Verified/Mismatch statuses or an explicit bit claim a final check.
    return job['verified_mask'] != '0' or any(job[k] in ('8', '9')
        for k in ('copy_status', 'color_fill_status'))


def _submission(fields, job, status):
    """Check observable milestones. No stage is reconstructed from LOAD count."""
    mode, init, stage, reason, *numbers, return_fault = _match(
        r"mode=(unknown|legacy|execlists|leg_init|leg_exec|leg_ok[01]) init_stop=([01]) "
        r"stage=(none|admission|first_word|descriptor|before_load|load|posting|retirement|park|detach|restore|release) "
        r"reason=(none|legacy_unsupported|owner|clock|ring_valid|ring_start|ring_head|ring_tail|ring_control|"
        r"ring_mode|ring_endpoint|hwsp|csb|queue|active|unreadable|eir|esr|mode_changed|idle_lost|stopped|"
        r"pte|binding|engine|no_receipt|retire_failed|park_failed|detach_failed|restore_failed|release_failed|"
        r"sq_busy|sq_changed|content|gt_fault) words=([0-4]) attempt=([01]) posted=([01]) retired=([01]) "
        r"sampled=([01]) stop=([01]) idle=([01]) pte=([0-7])/([0-7]) cancel=([01]) sq_restored=([01]) "
        r"ring=([0-2]) binding=([0-2])"
        r"(\.(?:capture|bind|detach|ggtt|vtd|resume|cache|free|activate)"
        r"\.(?:image|hws|csb|sq|engine|pte|root|stop))?", fields)
    words, attempt, posted, retired, sampled, stop, idle, installed, restored, cancel, sq, ring, binding = (
        int(value) for value in numbers)
    submitted = int(job['submitted_mask'])
    _require((stage == 'none') == (reason == 'none') and (mode != 'unknown' or init == '0')
             and max(stop, idle) <= sampled and restored <= installed
             and (not installed or status['dma_transition'] != 'NOT_STARTED'),
             'inconsistent submission snapshot')
    closed = mode in ('leg_ok0', 'leg_ok1')
    if _data_checked(job):
        _require(retired and installed == restored == 7 and sq
                 and status['dma_transition'] == 'RESTORED' and (mode == 'execlists' or closed)
                 and stage in ('none', 'release'), 'data verdict before resource return')
    if mode.startswith('leg') and stage == 'admission' and return_fault and return_fault.startswith('.activate.'):
        if reason in ('owner', 'clock', 'gt_fault'):
            resume = (mode == 'leg_exec' and reason == 'gt_fault' and return_fault == '.activate.stop'
                      and not (installed or cancel or sq or ring or binding)
                      and job['candidate_execution'] == 'QUARANTINED' and status['dma_transition'] == 'QUARANTINED')
            _require(resume or mode in ('legacy', 'leg_init'), 'unconfirmed activation after revocation')
        if reason in ('queue', 'ring_mode', 'binding', 'mode_changed'):
            _require(mode == 'leg_init', 'ambiguous activation misreported')
    if mode.startswith('leg_'):
        _require(sampled, 'missing initial mode')
        _require(not (return_fault and return_fault.startswith('.capture.')), 'capture fault after adoption')
    if mode == 'legacy':
        _require(not (installed or cancel or sq), 'mutation without working mode')
        if return_fault and return_fault.startswith(('.capture.', '.activate.')):
            _require(sampled and stage == 'admission' and not (ring or binding)
                     and status['dma_transition'] == 'NOT_STARTED'
                     and (return_fault == '.capture.image' or return_fault.endswith(('.hws', '.csb', '.sq', '.engine')))
                     and (reason == 'engine' or (reason == 'owner' and return_fault == '.activate.engine')
                          or (reason == 'gt_fault' and return_fault in
                              ('.capture.image', '.capture.engine', '.activate.engine'))),
                     'unreachable pre-adoption fault')
    if mode == 'leg_init':
        failure = (reason == 'binding' and return_fault in ('.activate.hws', '.activate.sq', '.activate.csb')
                   or reason in ('mode_changed', 'queue', 'ring_mode', 'owner', 'clock', 'gt_fault', 'engine')
                   and return_fault == '.activate.engine')
        _require(not (installed or cancel or attempt or sq or ring or binding) and failure
                 and stage == 'admission' and job['candidate_execution'] == 'QUARANTINED'
                 and status['dma_transition'] == 'NOT_STARTED', 'ambiguous mode write without custody')
    if mode == 'leg_exec':
        _require(job['candidate_execution'] != 'BLOCKED', 'unconfirmed working mode')
    if closed:
        _require(installed == restored == 7 and sq and (retired or cancel)
                 and (mode != 'leg_ok1' or retired), 'invalid native closure')
    _require((not words or ((mode in ('execlists', 'leg_exec') or closed) and installed == 7))
             and (not attempt or (words == 4 and not cancel and sq <= retired))
             and retired <= posted <= attempt and (not submitted or posted)
             and (job['verified_mask'] == '0' or retired) and (not retired or submitted)
             and (not cancel or not words or sq), 'inconsistent publication or cancellation')
    before = stage in ('first_word', 'descriptor', 'before_load')
    _require((not before or not attempt) and (stage != 'first_word' or words <= 1)
             and (stage != 'descriptor' or words) and (stage != 'before_load' or words == 4)
             and (stage != 'load' or (posted and not submitted))
             and (stage != 'posting' or (attempt and not posted))
             and (stage != 'retirement' or submitted)
             and (not sq or attempt or cancel or job['candidate_execution'] == 'QUARANTINED')
             and (not words or attempt or cancel or job['candidate_execution'] == 'QUARANTINED'),
             'inconsistent first failure stage')
    if before and reason in ('hwsp', 'csb', 'binding', 'content'):
        _require(binding == 2, 'missing binding failure')
    if reason in ('ring_start', 'ring_head', 'ring_tail', 'ring_endpoint', 'ring_control'):
        _require(ring == 2, 'missing ring rejection')
    if reason == 'legacy_unsupported':
        _require(stage == 'admission' and mode == 'legacy' and not installed and not words
                 and not cancel and status['dma_transition'] == 'NOT_STARTED',
                 'legacy rejection after mutation')
    if job['candidate_execution'] == 'HARDWARE_PASSED':
        _require((mode == 'execlists' or closed) and not return_fault and reason == 'none' and retired and stop and idle and restored == 7
                 and sq and ring == binding == 1, 'incomplete submission evidence')


def _submission_row(lines, session, job, status):
    line = _one(lines, 'submission_v', required=False)
    if line is None:
        return None
    header = 'submission_v1=valid sid=' + session + ' '
    _require(len(lines) >= 12 and line == lines[-11] and line.startswith(header),
             'misplaced submission or mismatched SID')
    fields = line[len(header):]
    _submission(fields, job, status)
    return 'submission ' + fields


def _client_build(tag, sid, historical_tl14):
    version = '14' if historical_tl14 else '15'
    build, session = _match('candidate_telemetry=' + version + r' build=([a-f0-9]{40}) sid=([a-f0-9]{32})', tag)
    _require(session == sid and build != '0'*40, 'invalid telemetry SID or build')
    return build


def _check_gt(kind, step, raw, sample, submission, job):
    """Validate the last clean GT sample or the first failed read."""
    at, value = int(step), int(raw, 16)
    attempted = ' attempt=1 ' in submission
    if kind == '0':
        _require(at == value == 0 and sample == '0' and not attempted, 'missing or unexpected GT data')
    else:
        _require(1 <= at <= 18, 'invalid GT stage')
        # All ones indicates an unreadable register even though VALID is set.
        observed = ('4' if value == UINT32_MAX else '1' if not (value & 1)
                    else '2' if at == 1 else '3')
        _require(kind == observed, 'inconsistent GT sample')
    failed = kind in ('2', '3', '4')
    _require(not failed or (sample == '0' or at >= (8 if sample == '2' else 2)),
             'GT failure before recorded cold snapshot')
    _require(not (failed and at <= 11 and attempted)
             and (at not in (12, 13) or attempted), 'GT stage contradicts LOAD')
    # CopyJob publishes verdicts only after cleanup. A later owner-close
    # fault can retain verified checks but cannot certify success.
    if _data_checked(job):
        _require(at == 18 or (at == 17 and not failed and ' stage=release ' in submission),
                 'data verdict before GT return')
        _require(not failed or (job['candidate_execution'] == 'QUARANTINED'
                 and ' stage=release ' in submission), 'unheld GT close failure')
    if ' reason=gt_fault ' in submission:
        # Only the first reason pins the stage. A later fault can still
        # be sampled during recovery from another, already recorded error.
        stage = submission.split(' stage=', 1)[1].split()[0]
        phases = dict(admission=range(1, 10), first_word=(10,), descriptor=(10,),
                      before_load=(10, 11), posting=(12,), retirement=(12, 13),
                      park=(14,), detach=(15,), restore=(16,), release=(17, 18))
        _require(failed and at in phases.get(stage, ()), 'unconfirmed GT fault or wrong stage')
        if stage == 'admission' and submission.startswith('submission mode=leg_exec '):
            _require(at == 9, 'wrong resume stage')
    _require(job['candidate_execution'] != 'HARDWARE_PASSED' or (kind == '1' and at == 18),
             'missing clean final GT sample')


def _check_ctl(kind, step, raw, sample, submission, job):
    """Match the first fault, or final idle sample, independently of GT."""
    at, value = int(step), int(raw, 16)
    attempted = ' attempt=1 ' in submission
    if kind == '0':
        _require(at == value == 0 and sample == '0' and not attempted, 'missing RESET_CTL')
    else:
        _require(1 <= at <= 18, 'invalid RESET_CTL stage')
        if kind == '7':
            _require(value != 0, 'idle GDRST conflict')
        elif kind == '6':
            _require(3 <= at <= 6 and not (value & 4), 'invalid reset handshake')
        elif kind == '5':
            _require(value == 0, 'unexpected value without a mapping')
        elif kind == '1':
            _require(not (value & 4) and (3 <= at <= 6 or not (value & 1)),
                     'unclean RESET_CTL')
        else:
            observed = ('4' if value == UINT32_MAX else '2' if value & 4
                        else '3' if value & 1 else '1')
            _require(kind == observed, 'inconsistent RESET_CTL value')
    failed = kind not in ('0', '1')
    _require(not failed or (sample == '0' or at >= (8 if sample == '2' else 2)),
             'RESET_CTL failure before cold sample')
    _require(not (failed and at <= 11 and attempted) and (at not in (12, 13) or attempted),
             'RESET_CTL stage contradicts LOAD')
    if _data_checked(job):
        _require(at == 18 or (at == 17 and not failed and ' stage=release ' in submission),
                 'verdict before reset guard return')
        _require(not failed or (job['candidate_execution'] == 'QUARANTINED'
                 and ' stage=release ' in submission), 'unheld reset failure')
    if ' reason=engine ' in submission and submission.startswith('submission mode=leg_init '):
        _require(failed and at <= 8, 'missing reset failure during activation')
    _require(job['candidate_execution'] != 'HARDWARE_PASSED' or (kind == '1' and at == 18),
             'missing clean final RESET_CTL sample')


def _check_origin(origin, submission, cold, csb, expected_build, historical_tl13, historical_tl14, job):
    """No version inference from optional frames or cursor values."""
    if not origin:
        _require(not historical_tl14 and expected_build is None and not csb and not (cold and ' reset=' in cold),
                 'missing kernel telemetry declaration')
        _require(not submission or ' reason=gt_fault ' not in submission, 'missing GT evidence')
        # A lost submission row must not downgrade an execution to a positive
        # ROUTE_3 receipt. Old negative observations remain diagnostically useful.
        _require(historical_tl13 or job['candidate_execution'] != 'HARDWARE_PASSED',
                 'positive claim without versioned telemetry')
        _require(historical_tl13 or not (submission and (submission.startswith('submission mode=leg_')
                 or (submission.startswith('submission mode=execlists ') and ' attempt=1 ' in submission))),
                 'unversioned submission, use --historical-tl13 only for known historical reports')
        return
    version = '14' if historical_tl14 else '15'
    suffix = '' if historical_tl14 else r' ctl=([0-7])([0-9]{2})([0-9a-f]{8})'
    build, sample, park, kind, step, raw, *ctl = _match(
        'origin tl=' + version + r' build=([a-f0-9]{40}) sample=([012]) park=([0-9a-f]{20}) '
        r'gt=([0-4])([0-9]{2})([0-9a-f]{8})' + suffix, origin)
    _require(not historical_tl13 and build != '0'*40 and submission
             and (expected_build is None or build == expected_build), 'unexpected telemetry build')
    _check_gt(kind, step, raw, sample, submission, job)
    if ctl:
        _check_ctl(*ctl, sample, submission, job)
    valid = int(park[:2], 16)
    _require(valid in (0, 1, 3, 7, 15, 31), 'invalid reset sample validity')
    for bit, (start, end) in enumerate(((2, 3), (3, 4), (4, 8), (8, 16), (16, 20))):
        _require(valid & (1 << bit) or not int(park[start:end], 16), 'unobserved reset data')
    if sample == '0':
        _require(not valid, 'unexpected reset data')
    elif sample == '1':
        # A failed reset can stop on either side of each CTL sample.
        # Validate completed handshakes, but preserve the failed reading.
        lo, hi, phase = _match(r'cold csb_lo=(\d+) csb_hi=(\d+) .* reset=([0-9])', cold or '')
        phase = int(phase)
        flags = ((0,),) * 4 + ((0, 1), (1, 3), (3,), (3,), (7,), (7, 15, 31))
        _require(valid in flags[phase] and park[2] in '01234567' and park[3] in '01234567'
                 and (phase < 5 or park[2] in '23') and (phase < 6 or park[3] in '023'),
                 'inconsistent reset phase and samples')
        # A bad reset cursor itself is valid failure evidence at phase 8.
        if phase == 9:
            entry = _number(lo, 255) + 256 * _number(hi, 255)
            _require(int(park[4:8], 16) in (entry, 0, 0x7007), 'unconfirmed reset cursor')
    # A sampled READY without REQUEST cannot authorize its reappearance.
    # Preserve 2 -> 3 only at the failed second admission, before GDRST #2.
    if sample == '2' or (sample == '1' and phase >= 6):
        _require(park[2:4] != '23', 'REQUEST reappeared after loss')
    if valid == 31:
        # Reading the mode cursor implies the HWSTAM check already passed.
        _require((int(park[8:16], 16) & 0x199) == 0x199, 'unconfirmed interrupt mask')
    if sample == '2':
        _require(valid == 31 and park[2] in '23' and park[3] in '023', 'unconfirmed reset')
        entry = int(csb.split()[1][4:]) if csb and csb.startswith('csb raw=') else -1
        reset, switched = int(park[4:8], 16), int(park[16:], 16)
        _require(reset in (entry, 0, 0x7007) and switched in (reset, 0, 0xf00f),
                 'unexpected pointer transition')
    _require((bool(cold), bool(csb)) == (sample != '0', sample == '2')
             and (not cold or ' reset=' in cold), 'missing or unexpected kernel sample')


def kernel_refusal(log, sid=None, *, expected_build=None, historical_tl13=False, historical_tl14=False):
    """Extract a negative diagnostic from the kernel alone, never a successful receipt."""
    if sid is None:
        ids = set(re.findall(r'(?:^| )n150_sid=([0-9a-f]{32}) n150_', log, re.M))
        _require(len(ids) == 1, 'select one kernel session with --sid')
        sid = ids.pop()
    _require(re.fullmatch('[a-f0-9]{32}', sid) and sid[:16] != sid[16:]
             and not {sid[:16], sid[16:]} & {'0'*16, 'f'*16}, 'invalid SID')
    key = 'n150_sid=' + sid
    rows = []
    for line in log.splitlines(keepends=True):
        if key not in line:
            continue
        head, _, row = line.partition(key)
        _require((not head or head.endswith(' ')) and line.count('n150_sid=') == 1
                 and row.startswith(' n150_') and row.endswith(' end\n'), 'damaged kernel frame')
        if row.startswith((' n150_final ', ' n150_platform_final ', ' n150_cleanup_final ', ' n150_execution_final',
                           ' n150_origin', ' n150_submission ', ' n150_cold ', ' n150_csb ')):
            rows.append(row[6:-5])
    csb = rows.pop() if rows and rows[-1].startswith('csb ') else ''
    cold = rows.pop() if rows and rows[-1].startswith('cold ') else ''
    execution = rows.pop(3) if len(rows) > 3 and rows[3].startswith('execution_final ') else ''
    origin = rows.pop(3) if len(rows) > 3 and rows[3].startswith('origin ') else ''
    _require(len(rows) == 4, 'incomplete or duplicate kernel refusal')
    final, platform, cleanup, submission = rows
    outcome, startup, teardown, elapsed, submitted, verified, copy, cr, fill, fr = _match(
        r'final outcome=([145]) startup=(-?\d+) teardown=(-?\d+) elapsed_us=(\d+) '
        r'submitted=([03]) verified=([0-3]) copy=([0-9]|1[0-2])/([0-6]) fill=([0-9]|1[0-2])/([0-6])', final)
    _number(startup, INT32_MAX, INT32_MIN)
    _number(elapsed, (1 << 63)-1)
    _require(bool(_number(teardown, INT32_MAX, INT32_MIN)) == (outcome == '5')
             and (submitted == '3' or verified == '0') and (outcome != '1' or submitted == '0'),
             'bad terminal state')
    state = {'1': 'BLOCKED', '4': 'FAILED', '5': 'QUARANTINED'}[outcome]
    if platform == 'platform_final unavailable=1':
        dma = 'unavailable'
    else:
        dma, = _match(r'platform_final first=[A-Z0-9_]+ stage=[a-z0-9_]+ native=-?\d+ '
                      r'phase=(?:[a-z0-9_]+|DMAR|EFI_VM|DRHD|GT|GuC) '
                      r'dma=(NOT_STARTED|ATTEMPTED|ACTIVE|RESTORED|QUARANTINED) picture=[0-2]', platform)
    if cleanup in ('cleanup_final cleanupReported=0 status=unavailable',
                   'cleanup_final cleanupReported=unavailable status=unavailable'):
        result = 'unavailable'
    else:
        result, = _match(r'cleanup_final cleanupReported=1 status=(-?\d+)', cleanup)
        _require(bool(_number(result, INT32_MAX, INT32_MIN)) == (outcome == '5'),
                 'cleanup result contradicts teardown')
    _require(submission.startswith('submission '), 'missing submission frame')
    fields = submission.removeprefix('submission ')
    job = dict(submitted_mask=submitted, verified_mask=verified, candidate_execution=state,
               startup=startup, copy_status=copy, color_fill_status=fill, copy_result=cr, color_fill_result=fr)
    statuses = _job_results(job)
    if submitted == '3':
        gpu = 'PUBLISHED' if statuses == [10, 10] else 'RETIRED'
        _require((' retired=1 ' in submission) == (gpu == 'RETIRED'), 'unconfirmed retirement')
    else:
        gpu = 'UNCERTAIN' if statuses == [12, 12] else 'NONE'
    # Keep short, older negative receipts readable. Never discard an
    # actual execution witness or reconstruct a missing report as a pass.
    if execution and execution != 'execution_final merged=0 gpu=unavailable verification=unavailable':
        check = 'COMPLETE' if verified == '3' else 'NONE' if verified == '0' else 'PARTIAL'
        _require(execution == f'execution_final merged=1 gpu={gpu} verification={check}'
                 and dma not in ('unavailable', 'ACTIVE', 'ATTEMPTED'), 'invalid merged execution')
    if gpu in ('PUBLISHED', 'UNCERTAIN') or dma == 'QUARANTINED':
        _require(state == 'QUARANTINED' and dma == 'QUARANTINED' and verified == '0',
                 'unconfirmed ownership after submission')
    _submission(fields, job, dict(dma_transition=dma))
    _check_origin(origin, submission, cold, csb, expected_build, historical_tl13, historical_tl14, job)
    _validate_cold(cold, submission, csb, historical_tl14)
    # Export only validated fields. No raw syslog prefixes or unrelated rows.
    return ' '.join(x for x in (f'kernel_refusal sid={sid} outcome={state} {fields} dma={dma} cleanup={result}',
                               origin, cold, csb) if x)


def _stats(record):
    name, *counts = _match(r"ggtt=([a-z_]+) checked=(\d+) zero=(\d+) occupied=(\d+) "
                           r"unstable=(\d+) unavailable=(\d+) longest=(\d+) metadata=(\d+)", record)
    checked, zero, busy, drift, missing, span, meta = [_number(s, 512) for s in counts]
    # Each occupied word can separate at most two runs. Discovery
    # stops at the first unreadable/changing word, never skipping over it.
    _require(checked == zero + busy + drift + missing and meta <= busy and span <= zero
             and zero <= (busy + 1) * span, 'contradictory GGTT statistics')
    if name in ('not_run', 'invalid', 'bounds', 'engine_unavailable_before',
                'engine_changing_before', 'engine_busy_before'):
        _require(checked == 0, 'unobserved GGTT data')
    elif name in ('owner_lost', 'pte_changing', 'pte_unavailable'):
        _require(drift == (name == 'pte_changing') and missing == (name == 'pte_unavailable'),
                 'unexpected partial observation')
    else:
        _require(checked == 512 and not drift and not missing and (
            (name == 'ready' and span >= 4 and zero >= 7)
            or (name == 'leased' and meta and zero + meta >= 7)
            or (name == 'no_context' and span < 4)
            or (name == 'no_extras' and span >= 4 and zero < 7)
            or name in ('engine_unavailable_after', 'engine_changing_after', 'engine_busy_after')),
            'inconsistent GGTT observation')
    return name


def _placement(prepare, windows, grant, ranges, job, proof_index, scan4=None):
    reason, preflight, stats = _match(r"prepare reason=([a-z][a-z0-9_]{0,47}) "
                                      r"preflight=([a-z][a-z0-9_]{0,47}) (ggtt=.+)", prepare)
    mode = _stats(stats)
    allowed, tried, first, selected, skip, reserve = _match(
        r"windows allowed=([0-8]) tried=([0-8]) first=(none|\d+) selected=(none|\d+) "
        r"skip=(no_context|no_extras|protected|none|no_grant|stale|deadline|map_failed|"
        r"unavailable|unstable|engine|denied|invalid|cleanup) reserve=(none|denied|held|released|retained)", windows)
    _require(grant.endswith(" v=4") == bool(scan4) and (mode != "leased" or scan4),
             "missing or extraneous GGTT v4 inventory")
    if scan4:
        grant = grant[:-4]
    source, allocation, inventory, eligible, pages, count = _match(
        r"grant source=(kernel|none) allocation=(none|issued|no_owner|reserved|unavailable|unstable|"
        r"no_context|no_aux|budget|lost) inventory=(\d+) eligible=(\d+) pages=([07]) ranges=([0-8])", grant)
    total = _number(inventory, 1048576)
    free = _number(eligible, total)
    _require(tried == count and len(ranges) == int(count) <= int(allowed)
             and (allocation == 'issued') == (pages == '7')
             and (source == 'kernel' or (not total and not ranges and allocation in ('none', 'no_owner')))
             and (pages == '0' or free >= 7), 'inconsistent grant')
    if scan4:
        keys = "z np p guard deny same run free span saved change miss last tail".split()
        values = _match("scan4 " + " ".join(k + r"=(\d+)" for k in keys), scan4)
        z, np, p, guard, deny, same, run, avail, span, saved, change, miss, last, tail = (
            _number(v, total) for v in values)
        seen, bad = z + np + p, change + miss
        # firstFit counts guard before checking the two reads. A failing
        # guard is not a class member and is never counted in deny.
        _require(source == 'kernel' and 0 < total <= 503*512
                 and seen + bad == total and bad <= 1 and guard == total // 512
                 and free + deny + seen // 512 == seen and free <= z + np,
                 'impossible v4 inventory')
        # A run may cross page boundaries but stays in a single value class.
        # Each class needs ceil(count / longest) or more runs. At most
        # seen - z + 1 runs of the single zero value can be separated.
        _require((not seen and not same and not run) or
                 (2*z - seen - 1 <= same < seen and 1 <= run <= min(same + 1, max(z, np, p))
                  and sum((v + run - 1) // run for v in (z, np, p)) <= seen - same),
                 'impossible v4 class runs')
        complete = total % 512 == 0 and not bad
        prior = (total - 1) // 512
        width = min(511, seen - prior * 512)
        # A lost owner or deadline can override the scan on unmap. At the
        # first checkpoint of a new window the final counters are already
        # reset, without incrementing inventory.
        if allocation in ('lost', 'budget'):
            _require(bad or total % 32 == 0, 'not a v4 scan checkpoint')
            if complete and not avail and not last:
                prior, width = guard, 0
        elif bad:
            _require(allocation == ('unstable' if change else 'unavailable'), 'wrong v4 read failure')
        else:
            _require(complete and allocation in ('no_context', 'no_aux', 'issued'),
                     'incomplete v4 allocation')
        previous = free - avail
        _require(0 <= span <= avail <= width and avail <= (width - avail + 1) * span
                 and 0 <= previous <= prior * 384 and 0 <= z - last <= previous + prior
                 and tail <= min(int(complete), last) and 0 <= avail - (last - tail) <= np
                 and saved <= min(7, avail - (last - tail)), 'impossible v4 final window')
        candidate = complete and span >= 4 and avail >= 7
        if allocation in ('no_context', 'no_aux'):
            _require(not candidate and not saved, 'unexpected v4 selection')
            if allocation == 'no_context':
                _require(span < 4, 'unexpected v4 context')
            elif span < 4:
                # A skipped window carrying the context had 4..6 slots.
                # Other skipped windows could have at most 384 each.
                _require(prior >= 1 and 4 <= previous <= (prior - 1)*384 + 6,
                         'missing previous v4 context')
        if pages == '7' or saved:
            # Lost or late allocation can report partially saved originals.
            _require(candidate and (pages != '7' or 7 - saved <= last - tail),
                     'unsupported v4 grant')
        if selected != 'none':
            raw = dict(item.split('=') for item in stats.split())
            meta = int(raw['metadata'])
            _require((mode == 'leased') == bool(saved) and last == int(raw['zero'])
                     and saved <= meta <= np and 7 - saved <= last-tail
                     and avail <= last-tail+meta and 512-last-meta <= p
                     and int(raw['longest']) <= span+tail, 'inconsistent v4 placement')
    indices = set()
    for i, row in enumerate(ranges, 1):
        index, observation = _match(fr"range ordinal={i} index=(\d+) (ggtt=.+)", row)
        _number(index, 511, 1)
        _stats(observation)
        _require(index not in indices and (i != 1 or first == index), 'duplicate or mismatched index')
        indices.add(index)
        if i == len(ranges):
            _require(observation == stats and selected in ('none', index), 'selected range mismatch')
    _require((first != 'none') == bool(ranges) and (ranges or mode == 'not_run')
             and ((selected == 'none' and reserve in ('none', 'denied'))
                  or (selected in indices and mode in ('ready','leased') and pages == '7'
                      and reserve in ('held', 'released', 'retained')))
             and (job['submitted_mask'] == '0' or selected != 'none'), 'inconsistent reservation')
    if proof_index is not None:
        # A skipped page either lacked four consecutive slots (at most
        # 127*3 + 3 = 384 eligible in 511) or had fewer than seven free.
        # Discovery includes the guard, which firstFit never counts.
        zero = int(dict(item.split('=') for item in stats.split())['zero'])
        blocks = total // 512
        if not scan4 and free == (blocks - 1) * 384 + zero:
            # Final slot is occupied. No trailing run is possible.
            peak = int(dict(item.split('=') for item in stats.split())['longest'])
            _require(zero <= (512 - zero) * peak, "inconsistent occupied guard")

        _require((reason, preflight) == ('ready', 'ready') and mode in ('ready','leased')
                 and selected == str(proof_index) and allowed == tried == '1'
                 and skip == 'none' and reserve == 'released'
                 and total % 512 == 0 and 1 <= blocks <= proof_index - 7
                 and (scan4 or zero - 1 <= free <= (blocks - 1) * 384 + min(zero, 511)),
                 'insufficient GGTT grant or return proof')


def _validate_cold(cold, submission, csb, historical_tl14):
    suffix = ' v=14' if historical_tl14 else ' v=15'
    extended = bool(cold and cold.endswith(suffix))
    _require(extended == bool(csb), 'unpaired CSB telemetry')
    # Capture.Engine can precede the snapshot or follow it on a second
    # register sample. All activation checks require a saved cursor.
    legacy = submission and submission.startswith('submission mode=legacy ')
    captured = legacy and (submission.endswith(('.capture.hws', '.capture.csb', '.capture.sq'))
                           or '.activate.' in submission)
    if not cold:
        _require(not captured and not (submission and submission.startswith('submission mode=leg_')),
                 'missing adoption sample')
        return
    lo, hi, eq, _, reset = _match(r'cold csb_lo=(\d+) csb_hi=(\d+) eq_invalid=([01]) '
                                 r'mask_all=([01])(?: reset=([0-9]))?', cold.removesuffix(suffix))
    low, high = _number(lo, 255), _number(hi, 255)
    _require(submission and submission.startswith('submission mode=leg'), 'unexpected cold sample')
    if legacy:
        _require(captured or submission.endswith('.capture.engine'), 'unreachable cold sample')
    raw = low + 256 * high
    init = submission.startswith('submission mode=leg_init ')
    if reset is not None:
        if legacy:
            _require(reset == '0' or (reset == '1' and '.activate.' in submission), 'invalid reset refusal')
        elif init:
            _require(int(reset) >= 2 and (not extended or reset == '9'), 'invalid reset phase')
        else:
            _require(reset == '9' and extended, 'adoption without BCS0 reset')
    else:
        _require(not extended, 'missing BCS0 reset phase')
    if low != high or low >= 12:
        _require((legacy and submission.endswith(('.capture.hws', '.capture.csb')))
                 or (raw in (7, 0x7007) and eq == '1' and (extended or legacy or init)),
                 'invalid CSB on adopted engine')
    if not extended:
        return
    _require(not legacy, 'seed without mode change')
    sample = _match('csb ' + ' '.join(key + r'=(\d+)' for key in
        'raw seed bind load done tail stop exit mask'.split()), csb)
    absent = 65536
    entry, seed, bind, load, done, tail, stop, exit_value, mask = [
        _number(n, absent) for n in sample]
    _require(raw == entry and seed < absent, 'invalid CSB snapshot')
    if init:
        _require(all(v == absent for v in (bind, load, done, tail, stop, exit_value, mask)),
                 'binding before adoption')
        return
    _require(seed == 0,
             'invalid CSB seed')
    fields = dict(x.split('=') for x in submission.split()[1:])
    if fields['words'] != '0' or fields['attempt'] == '1' or fields['mode'].startswith('leg_ok'):
        _require(bind == seed and mask < absent, 'missing private HWSP')
    if fields['attempt'] == '1':
        _require(load == seed and not (mask & 0x83), 'unseeded or masked LOAD')
    else:
        _require(done == tail == absent, 'unexpected CSB retirement')
    if fields['mode'].startswith('leg_ok'):
        _require(exit_value == seed, 'incomplete CSB release')
        if fields['retired'] == '1':
            _require(done == stop and done in (2, 0x2002) and tail == 2, 'invalid completed CSB')
        else:
            _require(stop == seed, 'invalid cancelled CSB')


def _compare_syslog(log, tag, panel, expected):
    """Match one complete stream. Other session IDs do not fill holes in this one."""
    rows, stages = [], []
    key = 'n150_sid=' + tag
    for line in log.splitlines(keepends=True):
        if key not in line:
            continue
        head, _, row = line.partition(key)
        _require((not head or head.endswith(' ')) and line.count('n150_sid=') == 1
                 and row.startswith(' n150_') and row.endswith(' end\n'), 'damaged syslog frame')
        body = row[6:-5]
        if (body.startswith('route stage=') and body != 'route stage=exercise_enter'
                and not body.startswith('route stage=exercise_return ')):
            stages.append(body.replace('route stage=', 'route=', 1))
        else:
            rows.append(body)
    _require(stages == panel and rows == expected, 'syslog and bundle disagree')


def _read_m2(rows, expected_build, sid, tl17=False, success=False):
    """Validate the fixed ioctl transcript independently of terminal v1."""
    jobs = 4 if tl17 else 3
    header = 'candidate_m2_v3' if tl17 else 'candidate_m2_v1'
    _require(len(rows) == jobs+1, 'unexpected M2 transcript length')
    suffix = (' cpu_scene=PASS frame_ram=PASS' if success else ' cpu_scene=NOT_RUN frame_ram=NOT_RUN') if tl17 else ''
    build, session, *counts = _match(
        header + r'=valid build=([a-f0-9]{40}) sid=([a-f0-9]{32}) '
        r'attempted=([0-4]) submitted=([0-4]) proved=([0-4]) verified=([0-4]) pixels=([0-3])' + suffix,
        rows[0])
    _require(build == expected_build and session == sid and build != '0'*40,
             'M2 client identity differs')
    tried, sent, proved, verified, pixels = map(int, counts)
    _require(jobs >= tried >= sent >= proved >= verified, 'M2 counters out of order')
    _require(tried <= verified + 1, 'M2 continued after unverified predecessor')
    timing = ' '.join(name + r'_us=(\d+)' for name in
                      'start prepare submit visible descriptor load poll proof readback return'.split())
    samples = []
    floor = 1
    for i, op in enumerate(('fill_a_x', 'copy_a_b', 'fill_a_y', 'batch4')[:jobs]):
        code, tag, *stamps = _match(
            f'm2_job={i + 1} op={op} ' + r'status=(\d+) tag=(\d+) ' + timing, rows[i+1])
        code, tag = _number(code, 12), _number(tag, 2046)
        values = [_number(x, UINT64_MAX) for x in stamps]
        samples.append(values)
        if i >= tried:
            _require(not (code or tag or any(values)), 'unexpected unattempted job')
        if i < verified:
            _require(code == 8 and tag == i + 1 and values[0] >= floor
                     and values == sorted(values) and values[-1] < 1 << 63
                     and 0 < values[7] - values[2] < 90000, 'invalid M2 retirement')
            floor = values[-1]
    return verified, pixels, samples


def validate_session_bundle(report, early, route, syslog=None, *, expected_build=None, historical_tl13=False, historical_tl14=False, m2=False, tl17=False):
    """Validate captured statements. An optional raw log supplies a separate witness."""
    if any(not isinstance(text, str) or not text.endswith("\n") or re.search(r"[^ -~\n]", text)
           for text in (report, early, route)):
        raise ValueError("truncated capture or invalid character")
    main, begin, trace = map(_bounded_ascii, (report, early, route))
    _require(not (tl17 and m2), 'choose a single receipt version')
    m2 = m2 or tl17
    jobs = 4 if tl17 else 3
    if m2:
        _require(expected_build and not historical_tl13 and not historical_tl14,
                 'M2 requires the exact source SHA')
        offset = len(main) - 13 - jobs
        _require(offset > 0 and main[offset + jobs + 1].startswith('candidate_observation='),
                 'missing or misplaced M2 transcript')
        m2_rows = main[offset:offset+jobs+1]
        main = main[:offset] + main[offset+jobs+1:]
    _require(not any(x.startswith(('m2_', 'candidate_m2')) for x in main),
             'unexpected M2 transcript, use --m2 with --expected-build')
    validate_capture(main, historical_tl14=historical_tl14)
    _require(_one(main, 'capture_stage=') == 'capture_stage=final early=recorded session=v1'
             and main[0] == _one(main, 'RENKU-N150 ') == 'RENKU-N150 RUN002 read-only report v5',
             'expected a session-bound terminal capture')
    _match(r'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=\d+',
           _one(main, 'probe_only '))
    sid = _one(main, 'candidate_session_v1=')
    first = _one(main, 'candidate_observation=').split()[1].partition('=')[2]
    first = first if first in ('NOT_RUN', 'RUNNING') else 'terminal'
    _require(begin == ['capture_stage=early', 'n150_report_exit=0', *main[:main.index(sid)],
                       sid, 'candidate_early=' + first], 'EARLY does not match probe, SID and observation')
    v1, _, v3, cache, scan, job = _joined(main[-10:-4])
    submission = _submission_row(main, sid.partition('=')[2], job, v3)
    telemetry = _one(main, 'candidate_telemetry', required=False)
    origin = _one(trace, 'origin ', required=False)
    _require(bool(telemetry) == bool(origin), 'unpaired client and kernel telemetry')
    if telemetry:
        build = _client_build(telemetry, sid.partition('=')[2], historical_tl14)
        _require(expected_build is None or build == expected_build, 'unexpected client build')
        expected_build = build
    events = [event for event in (origin, submission) if event]
    cold = _one(trace, 'cold ', required=False)
    csb = _one(trace, 'csb ', required=False)
    _check_origin(origin, submission, cold, csb, expected_build, historical_tl13, historical_tl14, job)
    _validate_cold(cold, submission, csb, historical_tl14)
    if cold:
        events.append(cold)
    if csb:
        events.append(csb)
    outcome = {'BLOCKED': 1, 'HARDWARE_PASSED': 3, 'FAILED': 4, 'QUARANTINED': 5}[job['candidate_execution']]
    success = outcome == 3
    if m2:
        _require(telemetry and submission and origin, 'missing M2 identity or submission')
        verified, pixels, samples = _read_m2(m2_rows, expected_build, sid.partition('=')[2], tl17, success)
        _require(not success or (verified == jobs and pixels == 3), 'incomplete M2 result')
    images = [s for s in trace if s.startswith('app_server_image=')]
    _require(images and all(re.fullmatch('app_server_image=(intel_extreme_n150|intel_extreme|'
                                         'framebuffer|vesa|unknown)', s) for s in images), 'bad image rows')
    panel = [s for s in trace if s.startswith('route=') and s != 'route=exercise_enter'
             and not s.startswith('route=exercise_return ')]
    _require(len(panel) <= 32, 'too many panel rows')
    for s in panel:
        if not success and s == 'route=clone_rollback retained=1':
            continue
        raw, = _match(r"route=(?:busy|owner_module|pci_reserve|n150_open|attach|detach|revoke|panel_delete|"
                      r"pci_release|owner_put|exercise_module) status=(-?\d+)", s)
        code = _number(raw, INT32_MAX, INT32_MIN)
        _require(not success or code == 0, 'panel failure during successful attempt')
    returned = _one(trace, 'route=exercise_return ')
    raw, = _match(r'route=exercise_return status=(-?\d+)', returned)
    _require((_number(raw, 0, INT32_MIN) == 0) == success
             and (outcome == 5 or job['startup'] in ('0', raw)), 'inconsistent attempt return')
    final = ('final outcome={outcome} startup={startup} teardown={teardown} elapsed_us={elapsed_us} '
             'submitted={submitted_mask} verified={verified_mask} copy={copy_status}/{copy_result} '
             'fill={color_fill_status}/{color_fill_result}').format(outcome=outcome, **job)
    stage = 'failure_stage={failure_stage} first_failure={first_failure}'.format(**v3)
    prepare = _one(trace, 'prepare ')
    timing = _one(trace, 'timing ')
    raw = _match(r"timing start_us=(\d+) prepare_us=(\d+) submit_us=(\d+) poll_us=(\d+) "
                 r"return_us=(\d+) budget_us=90000", timing)
    start, prep, submit, poll, returned_us = stamps = [_number(t, (1 << 63)-1) for t in raw]
    recorded = [s for s in stamps if s]
    end = start + int(job['elapsed_us'])
    _require(start and recorded == sorted(recorded) and recorded[-1] <= end < 1 << 63
             and (not submit or prep) and (not poll or submit)
             and (not prep or returned_us) and bool(poll) == (job['submitted_mask'] == '3'),
             'inconsistent timeline')
    proof = _one(trace, 'proof ', required=success)
    index = None
    if success:
        loads = str(jobs) if m2 else '1'
        ix, limit, proved = _match("proof load=" + loads + r" restored=7 index=(\d+) limit=(\d+) proved_us=(\d+)", proof)
        if m2:
            last = samples[-1]
            _require(start <= samples[0][0] and last[-1] <= returned_us and
                     (last[1], last[2], last[6], last[7]) == (prep, submit, poll, int(proved)),
                     'M2 witness and terminal receipt disagree')
        index = _number(ix, 510, 8)
        _require(index < _number(limit, 511) and poll <= _number(proved, (1 << 63)-1) <= returned_us
                 and 0 < int(proved) - submit < 90000 and submit + 90000 < 1 << 63,
                 'invalid execution deadline or aperture')
    else:
        _require(not proof, 'unexpected success proof')
    windows = _one(trace, 'windows ')
    grant = _one(trace, 'grant ')
    ranges = [s for s in trace if s.startswith('range ')]
    scan4 = _one(trace, 'scan4 ', required=False)
    scans = [scan4] if scan4 else []
    _placement(prepare, windows, grant, ranges, job, index, scan4)
    capture = _one(trace, 'capture ', required=False)
    if capture:
        read, put, mask = _match(r'capture read=(-?\d+) put=(-?\d+) failed_puts=([0-9a-f]{2})', capture)
        _require(not success and (_number(read, INT32_MAX, INT32_MIN) or int(mask, 16))
                 and bool(_number(put, INT32_MAX, INT32_MIN)) == bool(int(mask, 16)), 'diagnostic failure')
    polls = _one(trace, 'route_polls=')
    _match(r'route_polls=[1-4]', polls)
    proofs = [proof] if proof else []
    diagnostic = [capture] if capture else []
    marker = 'ok' if success else 'nonzero'
    route_format = 'renku_route_4' if submission else 'renku_route_3'
    tags = [telemetry] if telemetry else []
    _require(trace == ['format=' + route_format, 'scope=observations_only', *images, *tags, sid,
                       'syslog=readable', 'syslog_scope=current_session', *panel,
                       'route=exercise_enter', returned, final, stage, prepare, *events, timing, *proofs,
                       windows, grant, *scans, *ranges, *diagnostic, 'platform_marker=seen', 'cache_marker=seen',
                       'windows_marker=seen', 'exercise_return_marker='+marker, 'final_marker=seen',
                       polls, 'route_capture=complete', 'route_context=end'],
             'incomplete, contradictory or out-of-order ROUTE')
    if syslog is not None:
        picture = ('not_checked', 'equal', 'changed_or_unreadable').index(v1['picture'])
        cause = ('none', 'writer', 'unknown_alias', 'ownership_lost', 'read_error',
                 'changed', 'unavailable').index(scan['cause'])
        cleanup = v3['cleanup_native_status'] if v3['cleanup_reported'] == '1' else 'unavailable'
        _compare_syslog(syslog, sid.partition('=')[2], panel, [
            'route stage=exercise_enter', returned.replace('route=', 'route stage=', 1), final, prepare,
            ('platform_final first={first_failure} stage={failure_stage} native={native_status} '
             'phase={phase} dma={dma_transition} picture={picture}').format(phase=v1['phase'], picture=picture, **v3),
            f"cleanup_final cleanupReported={v3['cleanup_reported']} status={cleanup}",
            'execution_final merged=1 gpu={gpu_submission} verification={verification}'.format(**v3),
            'cache_final v4=1 valid_flags={valid_flags} reason={reason} stage={stage}'.format(**cache),
            f'scanout_final cause={cause}', *events, timing, *proofs, *diagnostic, windows, grant, *scans, *ranges])
    return job['candidate_execution']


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
    # Current V1..V4 joins already validated by _terminal can preserve
    # individual data checks even when the end-to-end verdict is negative.
    if current and 'capture_stage=final early=recorded session=v1' in lines:
        return rows[0].partition('=')[2].split()[0]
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


def native_mode_summary(validated):
    """Expand only the already validated, bounded wire tags. No hardware verdict."""
    result = re.search(r'(?:^| )mode=(leg_init|leg_exec|leg_ok[01]|legacy) ', validated)
    if not result:
        return None
    tag = result[1]
    working, disposition, ctl = {
        'legacy': ('none', 'no_switch', 'unknown'),
        'leg_init': ('unknown', 'activation_uncertain', 'unknown'),
        'leg_exec': ('execlists', 'closure_unconfirmed', 'unknown'),
        'leg_ok0': ('execlists', 'native_park_closed', '0'),
        'leg_ok1': ('execlists', 'native_park_closed', '1'),
    }[tag]
    return f'initial=legacy working={working} disposition={disposition} final_ctl={ctl}'


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("--late93", action="store_true", help="standalone pre-submit refusal, no boot trailer")
    parser.add_argument("--early", type=Path, help="check the EARLY and ROUTE session binding")
    parser.add_argument("--route", type=Path, help="requires --early, verifies text consistency only")
    parser.add_argument("--syslog", type=Path, help="optionally compare against the original session log")
    parser.add_argument("--kernel-only", action="store_true", help="read a failed session from saved syslog only")
    parser.add_argument("--sid", help="kernel-only boot ID, mandatory for multiple session IDs")
    parser.add_argument("--tl17", action="store_true", help="require TL17 3+1 batch receipts")
    parser.add_argument("--m2", action="store_true", help="require TL16 M2 records with --expected-build")
    parser.add_argument("--mode-detail", action="store_true", help="expand Legacy mode in a validated session")
    profile = parser.add_mutually_exclusive_group()
    profile.add_argument("--expected-build", help="require TL15 telemetry from this source SHA")
    profile.add_argument("--historical-tl13", action="store_true", help="read known TL13 adoption without a build stamp")
    profile.add_argument("--historical-tl14", action="store_true", help="read known TL14 reports without RESET_CTL")
    args = parser.parse_args()
    try:
        options = dict(expected_build=args.expected_build, historical_tl13=args.historical_tl13,
                       historical_tl14=args.historical_tl14)
        _require(not (args.expected_build is not None or args.historical_tl13 or args.historical_tl14) or args.kernel_only or args.route,
                 'build/version checks require --kernel-only or a session bundle')
        _require(not (args.m2 or args.tl17) or (args.expected_build and args.early and args.route and not args.kernel_only),
                 'M2 requires --early --route --expected-build')
        if args.kernel_only:
            _require(not (args.early or args.route or args.syslog or args.late93),
                     'use --kernel-only with a saved syslog and optional --sid')
            with args.report.open('rb') as raw:
                log = raw.read((16 << 20) + 1).decode('latin-1')
            _require(len(log) <= 16 << 20, 'syslog exceeds 16 MiB')
            refused = kernel_refusal(log, args.sid, **options)
            print(refused)
            if args.mode_detail and native_mode_summary(refused):
                print(native_mode_summary(refused))
            sys.exit(0)
        _require(args.sid is None, '--sid requires --kernel-only')
        with args.report.open("rb") as stream:
            data = stream.read(MAX_REPORT_BYTES + 1)
        if len(data) > MAX_REPORT_BYTES:
            raise ValueError("report exceeds bound")
        report_text = data.decode("ascii")
        if args.early or args.route or args.syslog:
            if not args.early or not args.route or args.late93:
                raise ValueError("use --early and --route together for current captures")
            log = None
            if args.syslog:
                with args.syslog.open('rb') as raw:
                    log = raw.read((16 << 20) + 1).decode('latin-1')
                _require(len(log) <= 16 << 20, 'syslog exceeds 16 MiB')
            with args.early.open("rb") as first, args.route.open("rb") as last:
                state = validate_session_bundle(report_text, first.read(MAX_REPORT_BYTES+1).decode("ascii"),
                                                last.read(MAX_REPORT_BYTES+1).decode("ascii"), log, m2=args.m2, tl17=args.tl17, **options)
            event = _one(report_text.splitlines(), 'submission_v', required=False)
            if event:
                print(event)
                if args.mode_detail and native_mode_summary(event):
                    print(native_mode_summary(event))
            if args.m2 or args.tl17:
                for line in report_text.splitlines():
                    if line.startswith(('candidate_m2_', 'm2_job=')):
                        print(line)
                if state == 'HARDWARE_PASSED':
                    if args.tl17:
                        print('stage=BCS0 PASS scope=offscreen jobs=4 blt=7 load=4')
                        print('stage=CPU_scene PASS scope=RAM NV12 P010 BT601 BT709 rotation=90,270')
                        print('stage=frame_ram PASS scope=CPU 1920x1200 scroll=1919x1199 commands=3 device_loads=0')
                        print('stage=renewal NOT_RUN reason=bounded_boot')
                        print('stage=desktop_GPU NOT_RUN reason=exclusive_offscreen_owner')
                        print('stage=RCS NOT_RUN reason=no_native_submit_provider')
                        print('stage=Iris NOT_RUN reason=no_Mesa_transport')
                        print('stage=VCS NOT_RUN reason=no_video_owner')
                        print('stage=MediaPlayer_GPU NOT_RUN reason=no_VCS_frames')
                    # The bounded series does not establish a frame rate.
                    for row in report_text.splitlines():
                        if not row.startswith('m2_job='):
                            continue
                        job = dict(item.split('=', 1) for item in row.split())
                        point = lambda name: int(job[name + '_us'])
                        path = 'start prepare submit visible descriptor load poll proof readback return'.split()
                        spans = [f'{a}_to_{b}_us={point(b) - point(a)}' for a, b in zip(path, path[1:])]
                        latency = point('proof') - point('submit')
                        print('m2_latency=' + job['m2_job'], *spans,
                              f'submit_to_proof_us={latency} remaining_us={90000-latency}')
            log_state = 'matched' if log is not None else 'not_supplied'
            scope = "historical_claim" if args.historical_tl13 or args.historical_tl14 else "claim"
            print(f"session=matched capture=complete syslog={log_state} {scope}={state}"
                  " (text consistency only, no hardware verdict)")
        else:
            print("candidate_ledger=" + (late93 if args.late93 else classify)(report_text) + " (text consistency only)")
    except (OSError, UnicodeDecodeError, ValueError) as err:
        parser.exit(2, f"invalid candidate ledger: {err}\n")
