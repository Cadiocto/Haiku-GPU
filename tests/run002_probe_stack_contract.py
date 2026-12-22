#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run #19 probe stack and two diagnostic-open source contract."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
run = root / "experiments/run002"
modules = [
    run / "kernel/Run002Module.cpp",
    run / "kernel/Run002Module.bcs0.cpp",
]
for path in modules:
    text = path.read_text()
    match = re.search(
        r"status_t probe\(n150_probe_snapshot\* result, size_t size\)(.*?)(?=\nstatus_t ops\()",
        text, re.S)
    assert match, f"probe() missing: {path}"
    body = match.group(1)
    assert "const auto reason = probePlatform(snapshot);" in body
    assert "Preflight::Ready" in body and "Preflight::UnsupportedDevice" in body
    assert "report.submissionEnabled = 0;" in body
    assert "const CopyJob job" not in body
    assert "JobProof proof" not in body
    assert '# pragma GCC diagnostic error "-Wframe-larger-than=4096"' in text
    assert "start_once" not in body

copy_job = (run / "CopyJob.cpp").read_text()
preflight = re.search(r"Preflight CopyJob::preflight\(JobProof& out\) const(.*?)(?=\nJobStatus CopyJob::prepare)", copy_job, re.S)
assert preflight
preflight_body = preflight.group(1)
assert "out = {};" in preflight_body
assert "const auto result = fPlatform.inspect(fPlatform.cookie, out);" in preflight_body
assert "if (result != Preflight::Ready)\n\t\treturn result;" in preflight_body
assert "lease.vendor != 0x8086" in preflight_body

driver = (run / "kernel/Run002ReportDriver.cpp").read_text()
open_probe = re.search(r"status_t openProbe\(.*?\n\}", driver, re.S)
assert open_probe
assert "(flags&O_ACCMODE)!=O_RDONLY" in open_probe.group(0)
assert "api->probe(snapshot,sizeof(*snapshot))" in open_probe.group(0)
assert "put_module(RENKU_N150_NO_SUBMIT_MODULE)" in open_probe.group(0)
assert "device_hooks sHooks={openProbe,closeProbe,freeProbe,reportControl,readProbe,noWrite," in driver

first = (run / "kernel/n150-report.cpp").read_text()
second = (run / "kernel/n150-candidate-report.cpp").read_text()
assert first.count("open(RENKU_N150_REPORT_FILE,O_RDONLY)") == 1
assert second.count('open("/dev/misc/n150_run002",O_RDONLY)') == 1
assert 'RENKU_N150_REPORT_FILE "/dev/misc/n150_run002"' in (run / "kernel/Run002Report.h").read_text()

publisher = (run / "owner/DisplayPublisher.inc").read_text()
assert publisher.count("exercise->start_once()") == 1
capture = (run / "kernel/live-capture-bcs0.sh").read_text()
assert "start_once" not in capture
assert "CandidateBootExercise" not in capture
capture_commands = [line.strip() for line in capture.splitlines()]
assert sum(line.startswith("/system/bin/n150-report >") for line in capture_commands) == 1
assert sum(line.startswith("/system/bin/n150-candidate-report >>") for line in capture_commands) == 1

print("PASS: probe stack fix preserves preflight refusal semantics and no-submit ABI")
print("PASS: both diagnostic clients open the same read-only device through openProbe")
print("PASS: CandidateBootExercise retains exactly one DisplayPublisher start_once path")
