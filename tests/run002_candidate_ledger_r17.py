#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Synthetic text-consistency regressions. None of these fixtures is hardware evidence."""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CLASSIFIER = ROOT / "experiments/run002/kernel/classify-candidate.py"
spec = importlib.util.spec_from_file_location("candidate_ledger", CLASSIFIER)
module = importlib.util.module_from_spec(spec)
assert spec.loader is not None
spec.loader.exec_module(module)
classify = module.classify

BOARD = module.EXACT
CAP4 = 0x01C0000C40660462
ECAP = 0x0000029A00F0505E
PLATFORM = ("platform_v2=loaded modules=7f live_usb=1 phase=complete "
            "engine_mask=07 failed_engine=0 parked=1 domain_restored=1 picture=equal")
PASS = ("candidate_execution=HARDWARE_PASSED startup=0 teardown=0 copy_status=8 copy_result=0 "
        "color_fill_status=8 color_fill_result=0 submitted_mask=3 verified_mask=3 elapsed_us=3900")


def walk(cap=CAP4, ecap=ECAP, prior="absent", selected=2):
    return (f"IGD CAP={cap:016x} ECAP={ecap:016x} SAGAW={(cap >> 8) & 31:02x} "
            f"MGAW={1 + ((cap >> 16) & 63)} prior_AW={prior} selected_AW={selected}")


def report(platform=PLATFORM, fmt=None, device=BOARD, ledger=PASS, tail=True):
    rows = [device, platform, fmt if fmt is not None else walk(), ledger]
    if tail:
        rows.append("capture=complete")
    return "\n".join(rows) + "\n"


def rejected(label, value):
    try:
        classify(value)
    except ValueError:
        print("REJECT", label)
        return
    raise AssertionError("unexpectedly accepted contradictory fixture: " + label)


# The 13 contradictory examples supplied by CP35 review.
negative_13 = {
    "board contradiction": report(device=BOARD + "\n" + BOARD.replace("confirmed", "rejected")),
    "ambiguous capture": report(device="capture=failed\n" + BOARD),
    "BCS but missing RCS and VCS0": report(platform=PLATFORM.replace("mask=07", "mask=01")),
    "undefined engine bit": report(platform=PLATFORM.replace("mask=07", "mask=87")),
    "old AW unsupported": report(fmt=walk(prior="1") .replace("prior_AW=1", "prior_AW=1", 1)),
    "wrong preferred AW": report(fmt=walk(CAP4 | 0x200, prior="2", selected=2)),
    "missing read drain": report(fmt=walk(CAP4 & ~(1 << 55))),
    "missing write drain": report(fmt=walk(CAP4 & ~(1 << 54))),
    "reserved ND": report(fmt=walk(CAP4 | 7)),
    "invalid ECAP": report(fmt=walk(CAP4, (1 << 64) - 1)),
    "IOTLB offset too low": report(fmt=walk(CAP4, 0)),
    "IOTLB offset out of map": report(fmt=walk(CAP4, 0x10000)),
    "overflow elapsed_us": report(ledger=PASS.replace("elapsed_us=3900", f"elapsed_us={1 << 64}")),
}
for name, text in negative_13.items():
    rejected(name, text)

# Additional contradictions from the CP36 review.
extra = {
    "duplicate candidate result": report() + PASS + "\n",
    "duplicate platform row": report(platform=PLATFORM + "\n" + PLATFORM),
    "duplicate capability row": report(fmt=walk() + "\n" + walk()),
    "missing final marker": report(tail=False),
    "capture marker not final": report().replace("capture=complete\n", "capture=complete\ntrailing=1\n"),
    "partial pair publication": report(ledger=PASS.replace("submitted_mask=3", "submitted_mask=1")),
    "verified not submitted": report(ledger=PASS.replace("submitted_mask=3", "submitted_mask=0")),
    "copy false success without verification": report(ledger=PASS.replace("verified_mask=3", "verified_mask=2")),
    "blocked after publication": report(ledger=PASS.replace("HARDWARE_PASSED", "BLOCKED")),
    "quarantine with clean teardown": report(ledger=PASS.replace("HARDWARE_PASSED", "QUARANTINED")),
    "failed despite full verified pass": report(ledger=PASS.replace("HARDWARE_PASSED", "FAILED")),
    "failed successful pair with zero elapsed time": report(ledger=PASS.replace(
        "HARDWARE_PASSED", "FAILED").replace("elapsed_us=3900", "elapsed_us=0")),
    "missing exact board": report(device="pci_8086_46d4_8039=rejected"),
    "unsupported SAGAW bit": report(fmt=walk(CAP4 | (1 << 11))),
    "MGAW below 39": report(fmt=walk((CAP4 & ~(0x3f << 16)) | (37 << 16))),
    "unsupported prior AW": report(fmt=walk(prior="1") .replace("SAGAW=04", "SAGAW=04")),
    "not ASCII": report().replace("capture=complete", "capture=complete\u2603"),
    "oversized": report() + ("x" * 17000),
    "unknown status encoding": report(ledger=PASS.replace("copy_status=8", "copy_status=99")),
    "result says success but mask absent": report(ledger=PASS.replace("verified_mask=3", "verified_mask=0")),
}
for name, text in extra.items():
    rejected(name, text)

# The 20 positive/safe CP35 controls. These are parser fixtures only.
controls = 0
for engine_mask in ("07", "0f", "17", "1f"):
    for cap, prior, selected in (
        (CAP4, "absent", 2),
        (CAP4, "2", 2),
        (CAP4 ^ 0x600, "1", 1),
        (CAP4 | 0x200, "2", 1),
        (CAP4 | 0x200, "1", 1),
    ):
        candidate = report(
            platform=PLATFORM.replace("mask=07", "mask=" + engine_mask),
            fmt=walk(cap, ECAP, prior, selected),
        )
        assert classify(candidate) == "HARDWARE_PASSED"
        controls += 1
assert controls == 20

# Preserve historical foreign-GPU QEMU NOT_RUN as NOT_RUN.
guest = ROOT / "experiments/run002/evidence/R17-USB-QEMU.txt"
assert classify(guest.read_text(encoding="ascii")) == "NOT_RUN"

# Historical owner R17 result is BLOCKED before publication, not hardware failure/pass.
owner = (ROOT / "experiments/run002/evidence/R17-CHUWI-OWNER-REPORT.md")
# The markdown owner report is descriptive, not a canonical captured TXT. Do not feed it
# to the classifier or manufacture a complete capture from the screenshot.

print(f"R17 ledger: rejected {len(negative_13)}/13 CP35 contradictions, "
      f"rejected {len(extra)} additional contradictions, preserved {controls}/20 synthetic "
      "consistency controls, QEMU NOT_RUN. No GPU execution.")
