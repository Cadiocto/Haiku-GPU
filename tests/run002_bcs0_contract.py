#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Static CP37-D boundary checks; no device access or hardware command."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUN = ROOT / "experiments" / "run002"
read = lambda p: p.read_text()

jam = read(RUN / "kernel" / "Jamfile.bcs0")
for token in (
    "Run002Module.cpp", "NativeCopySession.cpp", "CandidateEngineOwner.cpp",
    "CandidateBootExercise.cpp", "CandidateVendorProfile.cpp", "NativeTranslatedDma.cpp",
    "Platform46d4.cpp", "NativeDisplayOwner.cpp", "n150_run002",
    "n150-report", "n150-candidate-report",
):
    assert token in jam, f"missing required BCS0 target/source: {token}"
for token in (
    "NativeRenderService", "NativeRenderDriver", "n150_render",
    "n150-render-client", "BufferLab", "n150_buffer_lab",
    "PinnedRcsMemory", "NativeRcsGgtt", "Run002Rcs", "app_server",
    "libmedia", "FFmpeg", "VAAPI", "Iris", "Mesa",
):
    assert token not in jam, f"forbidden non-BCS0 dependency in Jamfile: {token}"

module = read(RUN / "kernel" / "Run002Module.bcs0.cpp")
assert '#include "CandidateBootExercise.h"' in module
assert "gN150BootExercise.info" in module
assert "gN150VendorProfile.info" in module
assert "&sInfo.info" in module
assert "NativeRenderService" not in module
assert "gN150RenderService" not in module

stage = read(RUN / "boot" / "stage-bcs0.sh")
assert "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d" in stage
assert "git -C \"$os\" status --porcelain" in stage
assert "renku-efi-inventory.patch" in stage
assert "dmar-provider.patch" in stage
assert "stage-pci-lease.sh" in stage
assert "stage-vtd-aml.sh" in stage
assert "stage-display-candidate.sh" in stage
launch_line = stage.index("launch_text,r'\\1launch \\2\\n\\1on initial_volumes_mounted'")
assert launch_line >= 0, "UserBootscript launch event must follow launch command"
assert "Jamfile.bcs0" in stage
assert 'bash "$src/boot/stage.sh"' not in stage
assert "n150-render-appserver.patch" not in stage
assert "stage-source.sh" not in stage
assert "render/" not in stage
assert "rcs/" not in stage

selector = read(RUN / "owner" / "select-candidate-bcs0-live.sh")
assert "N150CandidateLab" in selector
assert "live-boot.patch" in selector
assert "intel_extreme_n150_candidate" in selector
assert "n150-candidate-report" in selector
assert "n150_platform_46d4_contract" in selector
assert "n150-render-appserver.patch" not in selector

capture = read(RUN / "kernel" / "live-capture-bcs0.sh")
assert "/system/bin/n150-report" in capture
assert "/system/bin/n150-candidate-report" in capture
assert "capture=complete" in capture
assert "start_once" not in capture
assert "Bcs" not in capture
assert "Render" not in capture and "Rcs" not in capture

display = read(RUN / "owner" / "DisplayPublisher.inc")
attach = display.index("sBoundOwner->attach")
start_once = display.index("exercise->start_once")
assert attach < start_once, "candidate exercise must follow successful display-owner attach"
assert "kCandidateTag" in display and "intel_extreme_n150_candidate" in display

report_driver = read(RUN / "kernel" / "Run002ReportDriver.cpp")
assert "status_t noWrite" in report_driver
assert "return B_NOT_ALLOWED" in report_driver[report_driver.index("status_t noWrite"):]
assert "start_once" not in report_driver
assert "launch(" not in report_driver

candidate_report = read(RUN / "kernel" / "n150-candidate-report.cpp")
assert "candidate_masks submitted_mask=" in candidate_report
assert candidate_report.index("candidate_masks submitted_mask=") < candidate_report.index('puts(r.outcome==N150_NOT_RUN')
assert 'puts(r.outcome==N150_NOT_RUN ? "candidate_execution=NOT_RUN"' in candidate_report
assert "candidate_execution=%s startup=" in candidate_report

exercise = read(RUN / "kernel" / "CandidateBootExercise.cpp")
assert "bool sTried=false" in exercise
assert "if (sTried || gKernelShutdown)" in exercise
assert "sTried=true" in exercise
assert "sOwner->start" in exercise
assert "sOwner->close()" in exercise

profile = read(RUN / "kernel" / "CandidateVendorProfile.cpp")
for token in ("contract->retain", "contract->translation", "translated.complete()",
              "out.hardware", "out.vtd", "gKernelShutdown"):
    assert token in profile, f"strict ownership gate missing: {token}"

session = read(RUN / "kernel" / "NativeCopySession.cpp")
for token in ("fDma.acquire()", "fWake.acquire", "fCache.open", "fMmio.open",
              "fPlatform.exclusiveBcs0", "fDma.release()", "N150_FAIL_CLEANUP_FAILED"):
    assert token in session, f"BCS0 session invariant missing: {token}"

guest = read(RUN / "boot" / "check-guest-bcs0.sh")
assert "accel=tcg" in guest
assert '[[ "$transport" == usb ]]' in guest
assert "platform_v2=loaded modules=7f live_usb=1" in guest
assert "candidate_masks submitted_mask=0 verified_mask=0" in guest
assert "candidate_execution=NOT_RUN" in guest

package = read(RUN / "boot" / "check-candidate-package-bcs0.sh")
assert "RC2-ACCELERANTS-ACTUAL.txt" in package
assert "intel_extreme_n150_candidate" in package
assert "n150_platform_46d4_contract" in package
assert "FOREIGN_GPU_SUBMISSION=0" in package

host = read(RUN / "run-bcs0-host-tests.sh")
for token in ("-Wall -Wextra -Werror", "-fsanitize=undefined",
              "run002_vtd_register", "run002_pci_lease",
              "run002_candidate_status", "run002_bcs0_contract.py"):
    assert token in host, f"BCS0 host qualification missing: {token}"
for token in ("run002_media", "run002_rcs", "render-abi",
              "run002_app_server_adapter.py", "run002_pinned_vm"):
    assert token not in host, f"deferred test accidentally included: {token}"

workflow = read(ROOT / ".github" / "workflows" / "n150-live.yml")
assert "workflow_dispatch:" in workflow
assert "concurrency: n150-build" in workflow
assert "RenkuOS/Source" in workflow
assert "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d" in workflow
assert "@minimum-anyboot" in workflow
assert "stage-bcs0.sh" in workflow
assert "check-guest-bcs0.sh" in workflow
assert "check-candidate-package-bcs0.sh" in workflow
assert "n150-render-appserver.patch" not in workflow
assert "@nightly-anyboot" not in workflow
assert "n150_render" not in workflow
print("PASS: CP37-D BCS0-only staging, module ABI, owner gate and zero-command QEMU contracts")
