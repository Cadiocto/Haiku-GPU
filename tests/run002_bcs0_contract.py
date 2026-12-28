#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Static CP37-D BCS0 source/staging/report contract; no hardware execution."""
from pathlib import Path
import re
import shlex

ROOT = Path(__file__).resolve().parents[1]
RUN = ROOT / "experiments" / "run002"
read = lambda p: p.read_text()

jam = read(RUN / "kernel" / "Jamfile.bcs0")
for token in (
    "Run002Module.cpp", "NativeCopySession.cpp", "CandidateEngineOwner.cpp",
    "CandidateBootExercise.cpp", "CandidateVendorProfile.cpp", "NativeTranslatedDma.cpp",
    "NativeVtdOwner.cpp", "NativeVtdImage.cpp", "NativeGpuMmio.cpp",
    "NativeCachePolicy.cpp", "PinnedCopyMemory.cpp", "GgttReservation.cpp",
    "NativeEnginePark.cpp", "NativeDisplayOwner.cpp", "Platform46d4.cpp",
    "n150_run002", "n150-report", "n150-candidate-report",
):
    assert token in jam, f"missing BCS0/shared dependency: {token}"
for token in (
    "NativeRenderService", "NativeRenderDriver", "n150_render",
    "n150-render-client", "BufferLab", "n150_buffer_lab",
    "PinnedRcsMemory", "NativeRcsGgtt", "Run002Rcs", "app_server",
    "libmedia", "FFmpeg", "VAAPI", "Iris", "Mesa",
):
    assert token not in jam, f"deferred component leaked into BCS0 Jamfile: {token}"

module = read(RUN / "kernel" / "Run002Module.bcs0.cpp")
assert '#include "CandidateBootExercise.h"' in module
assert "gN150BootExercise.info" in module
assert "gN150VendorProfile.info" in module
assert "&sInfo.info" in module
assert "NativeRenderService" not in module
assert "gN150RenderService" not in module
match = re.search(r"module_info\* modules\[\]\s*=\s*\{([^}]*)\}",module,re.S)
assert match and match.group(1).count("gN150BootExercise.info")==1
assert match.group(1).count("gN150VendorProfile.info")==1
assert match.group(1).count("&sInfo.info")==1
assert "gN150RenderService" not in match.group(1)

# Private 4-level PPGTT is a shared BCS buffer dependency; the separate
# renderer PinnedAddressSpace/RCS service is deliberately not in this Jamfile.
pinned = read(RUN / "PinnedCopyMemory.cpp")
assert "buildPrivatePpgtt(" in pinned
assert '#include "PrivatePpgtt.h"' in read(RUN / "PinnedCopyMemory.h")

source = read(RUN / "boot" / "stage-source-bcs0.sh")
for token in (
    "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d",
    "git -C \"$os\" status --porcelain",
    'cp -r "$repo/src" "$repo/headers" "$os/"',
    "intel_extreme/N150Panel.inc",
    "renku-efi-inventory.patch", "Jamfile.bcs0",
    "SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;",
    "Provider.inc", "Run002DmarProvider.inc", "Run002DmarSnapshot.h",
    "dmar-provider.patch", "stage-pci-lease.sh", "stage-vtd-aml.sh",
):
    assert token in source, f"missing source stage contract: {token}"
assert 'bash "$run/boot/stage.sh"' not in source
assert "n150-render-appserver.patch" not in source
assert source.index("Provider.inc") < source.index("dmar-provider.patch")
assert source.index("dmar-provider.patch") < source.index("stage-pci-lease.sh")
assert source.index("stage-pci-lease.sh") < source.index("stage-vtd-aml.sh")

image = read(RUN / "kernel" / "stage-image-bcs0.sh")
# The launch stanza must preserve the command once and add a separate event
# directive; construct literal backslashes without fragile Python/JS escaping.
backslash = chr(92)
expected_launch_anchor = 'ls=once(r"(?m)^([ ' + backslash + 't]*)(launch /bin/sh ~/config/settings/boot/UserBootscript)' + backslash + 's*$"'
expected_launch_replacement = 'ls,r"' + backslash + '1' + backslash + '2' + backslash + 'n' + backslash + '1on initial_volumes_mounted"'
bad_launch_replacement = 'ls,r"' + backslash + '1' + backslash + 'n' + backslash + '1on initial_volumes_mounted"'
assert expected_launch_anchor in image
assert expected_launch_replacement in image
assert bad_launch_replacement not in image
# Existing launch events elsewhere in data/launch/user must not be mistaken
# for a duplicate in the UserBootscript job; only one event is added globally.
assert 'initial_event_count = len(re.findall(launch_event_pattern, ls))' in image
assert 'initial_event_count + 1' in image
assert 'user_boot = re.search(r"(?ms)^[ ' + backslash + 't]*job user-bootscript' in image
assert 'len(re.findall(launch_event_pattern, user_boot_body)) != 1' in image
assert 'if len(re.findall(r"(?m)^[ \\t]*on initial_volumes_mounted[ \\t]*$",ls)) != 1:' not in image
for token in (
    ".cp37d-bcs0-source-ready", "Jamfile", "N150CandidateLab",
    "n150-report", "n150-candidate-report", "intel_extreme.accelerant",
    "intel_extreme_n150.accelerant", "n150_offscreen_review",
    "n150_display_owner", "n150_platform_46d4_contract",
    "<driver>n150_run002", "app_server", "initial_volumes_mounted",
):
    assert token in image, f"missing minimal image stage contract: {token}"
# The staging helper contains two deliberate *negative* guards for the
# renderer adapter: one rejects the source file, the other rejects its package
# payload. Keep both exactly once and scan every other byte for accidental
# renderer wiring.
adapter_absence_guard = 'test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"'
package_renderer_guard = 'r"(?i)n150[_-](?:render|buffer|media)|NativeRenderAdapter|N150RenderAdapter|BufferLabDriver|Run002Rcs|PinnedRcsMemory|NativeRcsGgtt"'
assert image.count(adapter_absence_guard) == 1
assert image.count(package_renderer_guard) == 1
image_contract = image.replace(adapter_absence_guard, "").replace(package_renderer_guard, "")
for token in (
    "n150_buffer_lab", "buffer-lab-smoke", "libgame.so", "libmedia.so",
    "n150_render", "n150-render-client", "N150RenderAdapter",
    "n150-render-appserver.patch", "boot/stage.sh",
):
    assert token not in image_contract, f"unrelated image payload detected: {token}"

wrapper = read(RUN / "boot" / "stage-bcs0.sh")
for token in ("stage-source-bcs0.sh","stage-image-bcs0.sh",
              "stage-display-candidate.sh","select-candidate-bcs0-live.sh"):
    assert token in wrapper
assert wrapper.index("stage-source-bcs0.sh") < wrapper.index("stage-image-bcs0.sh")
assert wrapper.index("stage-image-bcs0.sh") < wrapper.index("stage-display-candidate.sh")
assert wrapper.index("stage-display-candidate.sh") < wrapper.index("select-candidate-bcs0-live.sh")
assert "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d" in wrapper

selector = read(RUN / "owner" / "select-candidate-bcs0-live.sh")
assert ".cp37d-bcs0-source-ready" in selector
assert ".cp37d-bcs0-image-stage" in selector
assert "N150CandidateLab" in selector
assert "intel_extreme_n150_candidate" in selector
assert "n150_platform_46d4_contract" in selector
assert "live-boot.patch" in selector
assert "n150-render-appserver.patch" not in selector

capture = read(RUN / "kernel" / "live-capture-bcs0.sh")
assert "/system/bin/n150-report" in capture
assert "/system/bin/n150-candidate-report" in capture
assert "capture=complete" in capture
assert "start_once" not in capture and "CandidateBootExercise" not in capture
assert "NativeRender" not in capture and "Rcs" not in capture

display = read(RUN / "owner" / "DisplayPublisher.inc")
assert display.index("sBoundOwner->attach") < display.index("exercise->start_once")
assert "kCandidateTag" in display and "intel_extreme_n150_candidate" in display

report_driver = read(RUN / "kernel" / "Run002ReportDriver.cpp")
assert "n150_valid_platform_status_v1" in report_driver
assert "n150_same_platform_status_v1" in report_driver
assert "n150_valid_platform_status_v2" in report_driver
assert "n150_merge_candidate_report" in report_driver
assert "found==B_ENTRY_NOT_FOUND" not in report_driver
assert "details.outcome=N150_REPORT_NOT_RUN" not in report_driver
assert "status_t noWrite" in report_driver
assert "return B_NOT_ALLOWED" in report_driver[report_driver.index("status_t noWrite"):]

cli = read(RUN / "kernel" / "n150-candidate-report.cpp")
for token in ("haveResult","haveV1","haveV2","n150_validate_candidate_report",
              "platform_v1=valid","platform_v2=valid","startup=%","teardown=%",
              "submitted_mask=%","verified_mask=%","gpu_submission=%s",
              "verification=%s","dma_transition=%s"):
    assert token in cli
assert "platform_v1=unavailable" not in cli
assert "platform_v2=unavailable" not in cli

result = read(RUN / "owner" / "CandidateBootResult.h")
assert "static_assert(sizeof(n150_candidate_result)==56)" in result
assert "case N150_NOT_RUN:" in result
assert "&& !r.elapsedUs" in result
state = read(RUN / "kernel" / "CandidateReportState.h")
assert "n150_candidate_result_matches_platform_v2" in state
assert "n150_valid_clean_usb_not_run_report" in state

first = read(RUN / "kernel" / "FirstFailure.h")
assert "if (!failure || status.firstFailure) return false;" in first
contract_test = read(ROOT / "tests" / "run002_report_contract.cpp")
for token in ("N150_FAIL_TREE_CHANGED","N150_FAIL_STAGE_PRIOR_TREE_RECHECK",
              "N150_FAIL_CLEANUP_FAILED","cleanupStatus=-8",
              "submitted==0","verified==0","N150_GPU_NONE",
              "N150_REPORT_QUARANTINED","N150_REPORT_BLOCKED"):
    assert token in contract_test

parser = read(RUN / "boot" / "verify-guest-report-bcs0.py")
for token in ("platform_v1=valid","platform_v2=valid","modules",
              "candidate_execution=NOT_RUN","submitted_mask=0",
              "verified_mask=0","gpu_submission","dma_transition",
              "capture=complete","lines[-1]"):
    assert token in parser

guest = read(RUN / "boot" / "check-guest-bcs0.sh")
for token in ("OVMF_CODE_4M.fd","OVMF_VARS_4M.fd","-vga std",
              "-device qemu-xhci","-device usb-storage","transport="):
    assert token in guest
assert "verify-guest-report-bcs0.py" in guest
assert "8086:46d4" not in guest

package = read(RUN / "boot" / "check-candidate-package-bcs0.sh")
assert "RENKU-N150-RUN002.txt" not in package
assert "candidate_execution=NOT_RUN" not in package
assert "intel_extreme.baseline" in package
assert "RC2-BASELINE-COMPARISON.txt" in package
assert "servers/app_server" in package
assert "N150RenderAdapter" in package

native = read(RUN / "kernel" / "verify-native-outputs-bcs0.sh")
targets = re.search(r"targets=\((.*?)\)",native,re.S).group(1)
assert "intel_extreme_n150_candidate" in targets
assert "intel_extreme.accelerant" in targets
assert "intel_extreme_n150.accelerant" in targets
assert not re.search(r"(?m)^\s*intel_extreme\s*$",targets)
assert "require_symbol intel_extreme_n150_candidate" in native

host = read(RUN / "run-bcs0-host-tests.sh")
for token in ("-Wall -Wextra -Werror","-fsanitize=undefined",
              "run002_report_contract.cpp","run002_guest_report_bcs0.py",
              "run002_vtd_register","run002_pci_lease","run002_bcs0_contract.py"):
    assert token in host
for token in ("run002_media","run002_rcs","run002_app_server_adapter.py",
              "NativeRenderService","PinnedRcsMemory","BufferLab","job-extra"):
    assert token not in host

workflow = read(ROOT / ".github" / "workflows" / "n150-live.yml")
assert "workflow_dispatch:" in workflow
assert "concurrency: n150-build" in workflow
assert "refs/heads/fix/intel-extreme-n150" in workflow
assert "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d" in workflow
assert "stage-bcs0.sh" in workflow and "@minimum-anyboot" in workflow
assert "gh run download 50750119798" in workflow
assert "check-candidate-package-bcs0.sh" in workflow and "check-guest-bcs0.sh" in workflow
assert "n150-render-appserver.patch" not in workflow
assert "@nightly-anyboot" not in workflow
assert "            intel_extreme\n" not in workflow
caller = read(ROOT / ".github" / "workflows" / "n150-offline-pipeline.yml")
assert "uses: ./.github/workflows/n150-live.yml" in caller and "  push:" in caller
assert "workflow_call:" in workflow and "concurrency:" not in caller
assert "github.event_name == 'workflow_dispatch'" in workflow.split("  offline-bcs0:", 1)[0]
offline_workflow = workflow.split("  offline-bcs0:", 1)[1]
assert "github.event_name == 'push'" in offline_workflow
assert offline_workflow.count('bash experiments/run002/boot/check-guest-bcs0.sh') == 2
assert offline_workflow.count('valid "$guest" usb ') == 1
assert offline_workflow.count('valid "$probes" usb probes ') == 1
assert offline_workflow.index('valid "$guest" usb ') < offline_workflow.index('valid "$probes" usb probes ')
assert offline_workflow.index('valid "$probes" usb probes ') < offline_workflow.index('QEMU_OVMF=PASS')
assert 'cmp "$RUNNER_TEMP/cp37d-pristine/haiku.hpkg" "$probes/haiku.hpkg"' in offline_workflow
assert 'mode=${7:-pristine}' in guest and 'if [[ "$mode" == probes ]]' in guest
assert guest.index('cmp "$iso" "$out/guest.img"') < guest.index('guest_probes.py" prepare')
assert guest.index('verify-guest-report-bcs0.py') < guest.index('guest_probes.py" verify')
assert offline_workflow.index('bash experiments/run002/boot/check-esp.sh') < offline_workflow.index(
    'bash experiments/run002/boot/check-guest-bcs0.sh') < offline_workflow.index('QEMU_OVMF=PASS')
assert 'cmp "$RUNNER_TEMP/cp37d-pristine/haiku.hpkg" "$guest/haiku.hpkg"' in offline_workflow
assert 'DISPOSABLE_COPY_ONLY' in offline_workflow and 'PHYSICAL_GPU=NOT_RUN' in offline_workflow
assert 'copy_a_b' in cli and 'batch4' in cli and 'N150_M2_HEADER' in cli and 'n150_valid_m2' in cli
assert 'CandidateM2.cpp' in jam and 'CandidateM2.cpp' in source
assert 'N150_M2_LIVE 1' in source and '&gN150BootM2.info' in module
assert 'RENKU_N150_READ_M2' in report_driver and 'n150_valid_m2' in report_driver
assert 'candidate_m2_v3=NOT_RUN' in parser and 'expected_sha' in guest
assert 'vfio' not in guest.lower() and 'accel=tcg' in guest and '-nic none' in guest
stage4 = offline_workflow.split("      - name: Stage 4 — exact native BCS0 Jam targets and minimum-anyboot", 1)[1].split("      - name: Stage 5 — native output inventory and RC2 qualification", 1)[0]
joined_jam = shlex.split(re.search(r'targets=\((.*?)\)', stage4, re.S).group(1))
joined_elf = shlex.split(targets) + ['n150_render']
assert 'targets+=(n150_render)' in native
assert len(joined_jam) == len(set(joined_elf)) == 10
assert sorted(name.removeprefix('<driver>') for name in joined_jam) == sorted(joined_elf)
assert "NATIVE_TARGETS=%s" in stage4 and "ELF64_X86_64=%s/%s" in offline_workflow
assert "cmp out/JAM-TARGETS.txt out/ELF-TARGETS.txt" in offline_workflow
assert "TL17_JOINED=1 bash experiments/run002/kernel/verify-native-outputs-bcs0.sh" in offline_workflow
assert "TL17_JOINED=1 TL17_DESKTOP=1 bash experiments/run002/boot/check-candidate-package-bcs0.sh" in offline_workflow
assert "sha256sum ISC.haiku ISC.libass Speex.speex Speex.speexdsp" in offline_workflow
print("PASS joined Live 10 Jam targets match the native ELF inventory, joined package and both ISC checks selected")
assert '-v "$PWD/os:/src"' in stage4
assert '-v "$PWD/os:$PWD/os"' in stage4
assert '-e CP37D_HOST_REPO_PATH="$PWD"' in stage4
assert 'git -C "$CP37D_HOST_REPO_PATH/os" rev-parse HEAD' in stage4
assert 'cd "$CP37D_HOST_REPO_PATH/os"' in stage4
assert 'cd generated.x86_64' in stage4
assert 'attribute_dir="$CP37D_HOST_REPO_PATH/os/generated.x86_64/attributes"' in stage4
assert 'attribute_define="-D' in stage4 and 'HAIKU_BUILD_ATTRIBUTES_DIR=' in stage4
assert 'grep -Fq -- "$attribute_define"' in stage4
assert 'test -d "$attribute_dir"' in stage4 and 'test -w "$attribute_dir"' in stage4
assert 'HOST_ATTRIBUTE_STORAGE=RUNNER_VISIBLE' in stage4
stage6 = offline_workflow.split("      - name: Stage 6 — HPKG, EFI/ESP and unbooted BCS0 Live ISO", 1)[1].split("      - name: Upload qualified unbooted BCS0 Live ISO", 1)[0]
assert 'find "$g/objects/haiku/x86_64/release/system/boot/efi"' in stage6
assert '-maxdepth 1 -type f -name haiku_loader.efi -print | sort' in stage6
assert "mapfile -t efi_loaders" in stage6
assert '[[ ${#efi_loaders[@]} -ne 1 ]]' in stage6
assert '[[ ! -s "${efi_loaders[0]}" ]]' in stage6
assert 'find "$g" -type f -name BOOTX64.EFI' not in stage6
assert 'bash experiments/run002/boot/check-esp.sh' in stage6
assert '"${fats[0]}" "${efi_loaders[0]}"' in stage6
assert 'NATIVE_EFI_LOADER_PATH=%s\\n' in stage6 and 'sha256sum "${efi_loaders[0]}"' in stage6
assert 'bash experiments/run002/boot/check-candidate-package-bcs0.sh' in stage6
assert 'tee out/BCS0-PACKAGE-VERIFY.log' in stage6
assert 'tee out/BCS0-ESP-VERIFY.log' in stage6
build_library_lines = [line.strip() for line in stage6.splitlines() if 'libroot_build.so' in line]
assert 'host_attribute_dir="$PWD/os/generated.x86_64/attributes"' in stage6
assert 'host_attribute_define="-D' in stage6 and 'HAIKU_BUILD_ATTRIBUTES_DIR=' in stage6
assert 'grep -Fq -- "$host_attribute_define"' in stage6
assert '[[ ! -d "$host_attribute_dir" || ! -w "$host_attribute_dir" ]]' in stage6
assert 'CP37D_HOST_ATTRIBUTE_STORAGE=PASS' in stage6
assert 'build_lib="$g/objects/linux/lib"' in stage6
assert '[[ ! -s "$build_lib/libroot_build.so" ]]' in stage6
assert 'export LD_LIBRARY_PATH="$build_lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"' in stage6
assert 'BUILD_TOOL_LIBRARY_PATH=%s\\n' in stage6
esp_lines = [line.strip() for line in stage6.splitlines() if '2>&1 | tee out/BCS0-ESP-VERIFY.log' in line]
assert esp_lines == ['2>&1 | tee out/BCS0-ESP-VERIFY.log']
assert len(build_library_lines) >= 1
assert 'set -euo pipefail' in stage6 and 'continue-on-error' not in stage6 and '|| true' not in stage6
esp_checker = read(RUN / "boot" / "check-esp.sh")
assert 'expected=$(realpath "${3:?pass freshly built EFI application}")' in esp_checker
assert 'cp /myfs/EFI/BOOT/BOOTX64.EFI' in esp_checker
assert 'cmp "$out/BOOTX64.EFI" "$expected"' in esp_checker
assert 'sha256sum "$expected"' in esp_checker
assert 'BCS0-NATIVE-CONTAINER-SESSION.log' in offline_workflow
assert 'BCS0-NATIVE-JAM-INNER.log' in offline_workflow
assert 'BCS0-MINIMUM-ANYBOOT-INNER.log' in offline_workflow
assert 'tee out/BCS0-native-build.log' not in offline_workflow
assert 'cp os/out-cp37d/bcs0-native-build.log out/BCS0-NATIVE-JAM-INNER.log' in offline_workflow
assert 'cp os/out-cp37d/minimum-anyboot-build.log out/BCS0-MINIMUM-ANYBOOT-INNER.log' in offline_workflow

package_checker = read(RUN / "boot" / "check-candidate-package-bcs0.sh")
evidence_argument = 'evidence_dir="${5:?pass evidence output directory}"'
evidence_create = 'mkdir -p "$evidence_dir"'
evidence_resolve = 'evidence=$(cd "$evidence_dir" && pwd)'
assert evidence_argument in package_checker
assert evidence_create in package_checker
assert evidence_resolve in package_checker
assert package_checker.index(evidence_argument) < package_checker.index(evidence_create)
assert package_checker.index(evidence_create) < package_checker.index(evidence_resolve)
assert package_checker.index(evidence_resolve) < package_checker.index('test -s "$hpkg"')
assert 'mkdir -p "$evidence"' not in package_checker

extract_anyboot = read(RUN / "kernel" / "extract-anyboot-test.sh")
precreate_hpkg = ': > "$out/haiku.hpkg"'
host_cd_to_output = "cd :%s"
copy_hpkg_to_host = "cp /myfs/system/packages/%s :haiku.hpkg"
assert host_cd_to_output in extract_anyboot
assert copy_hpkg_to_host in extract_anyboot
assert extract_anyboot.index(host_cd_to_output) < extract_anyboot.index(copy_hpkg_to_host)
assert ":%s/haiku.hpkg" not in extract_anyboot
assert extract_anyboot.index(precreate_hpkg) < extract_anyboot.index(host_cd_to_output)
assert extract_anyboot.index('test -s "$out/haiku.hpkg"') > extract_anyboot.index(copy_hpkg_to_host)
assert 'test ! -e "$out/haiku.hpkg"' in extract_anyboot

# Output directory validation must complete before the first bfs_shell process starts.
output_dir_resolution = 'out=$(realpath "${3:?pass existing output directory}")'
output_dir_guard = '[[ -f "$disk" && -d "$out" && -x "$bfs" ]]'
assert output_dir_resolution in extract_anyboot
assert output_dir_guard in extract_anyboot
assert extract_anyboot.index(output_dir_resolution) < extract_anyboot.index(output_dir_guard)
assert extract_anyboot.index(output_dir_guard) < extract_anyboot.index("lsout=$(printf")
assert 'mkdir -p "$RUNNER_TEMP/cp37d-pristine"' in offline_workflow
assert offline_workflow.index('mkdir -p "$RUNNER_TEMP/cp37d-pristine"') < offline_workflow.index("extract-anyboot-test.sh")

# cd and cp must be commands in one printf payload piped to one bfs_shell process.
hpkg_copy_stream = r"""printf 'cd :%s\ncp /myfs/system/packages/%s :haiku.hpkg\nexit\n' "$out" "${hpkg[0]}" | shell"""
assert hpkg_copy_stream in extract_anyboot
assert hpkg_copy_stream.count("| shell") == 1
assert extract_anyboot.index(precreate_hpkg) < extract_anyboot.index(hpkg_copy_stream)
assert extract_anyboot.index('test -s "$out/haiku.hpkg"') > extract_anyboot.index(hpkg_copy_stream)

# The after-boot report must use the same host cwd + relative-target pattern.
after_boot = extract_anyboot.split('if [[ ${4:-} == --after-boot ]]; then', 1)[1]
report_copy_stream = r"""printf 'cd :%s\nls /myfs/home/Desktop\ncp /myfs/home/Desktop/RENKU-N150-RUN002.txt :RENKU-N150-RUN002.txt\nexit\n' "$out" | shell"""
assert report_copy_stream in after_boot
assert report_copy_stream.count("| shell") == 1
assert after_boot.index('test ! -e "$out/RENKU-N150-RUN002.txt"') < after_boot.index(report_copy_stream)
assert after_boot.index('test -s "$out/RENKU-N150-RUN002.txt"') > after_boot.index(report_copy_stream)
assert 'cp /myfs/home/Desktop/RENKU-N150-RUN002.txt :%s/RENKU-N150-RUN002.txt' not in after_boot

# Runtime diagnostic instrumentation is applied to the pinned fs_shell before Jam builds bfs_shell.
host_path_instrumenter = read(RUN / "boot" / "instrument-fs-shell-host-path.py")
for token in (
    "CP37D_HOST_CD_RESULT=PASS", "CP37D_HOST_CD_RESULT=FAIL",
    "CP37D_HOST_ATTRDIR_RESULT=PASS", "CP37D_HOST_ATTRDIR_RESULT=FAIL",
    "CP37D_HOST_FSDOMAIN_OPEN_RESULT=PASS", "CP37D_HOST_FSDOMAIN_OPEN_RESULT=FAIL",
    "CP37D_HOST_CREATE_FILE_RESULT=PASS", "CP37D_HOST_CREATE_FILE_RESULT=FAIL",
    "CP37D_COPY_TARGET_OPEN_FALLBACK",
):
    assert token in host_path_instrumenter, f"missing runtime diagnostic marker: {token}"
instrumentation_invocation = 'python3 -B "$run/boot/instrument-fs-shell-host-path.py" "$os"'
assert instrumentation_invocation in source
assert source.index(instrumentation_invocation) < source.index('python3 - "$parent/Jamfile"')
assert "CP37D_HOST_HPKG_PRECREATE=PASS" in extract_anyboot
assert "CP37D_HOST_HPKG_EXTRACTION=PASS" in extract_anyboot
assert "CP37D_AFTER_BOOT_REPORT_EXTRACTION=PASS" in extract_anyboot


# Run #85: global Gen12 MOCS/PAT/L3CC is an owned initialization lifecycle,
# not a read-only comparison against assumed firmware defaults.
cache_policy = read(RUN / "kernel" / "NativeCachePolicy.cpp")
cache_policy_h = read(RUN / "kernel" / "NativeCachePolicy.h")
cache_evidence = read(RUN / "kernel" / "CachePolicyEvidence.h")
for token in (
    "kGlobalMocsCount=64", "kPrivatePatCount=8", "kL3ccCount=32",
    "gen12MocsEntry", "gen12L3ccPair", "snapshotTables()", "programTables()",
    "restoreTables()", "fOwner.quiesce", "fOwner.quiesced",
    "fOwner.unquiesce", "B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA",
    "CACHE_VALID_TABLES_READY", "kExpectedPat[8]={3,1,2,0,3,3,3,3}",
):
    assert token in cache_policy, f"cache-table initialization contract missing: {token}"
for token in (
    "globalMocs3==0x05", "pat[1]==1", "pat[2]==2", "pat[3]==0",
    "l3Pair==UINT32_C(0x00100030)", "return p==3",
):
    assert token in cache_policy_h, f"Gen12 PAT/MOCS/L3CC profile mismatch: {token}"
for token in (
    "CACHE_POLICY_TABLE_INIT_FAILED", "CACHE_POLICY_QUIESCE_FAILED",
    "CACHE_POLICY_PAT_TABLE_MISMATCH", "CACHE_VALID_TABLES_READY",
):
    assert token in cache_evidence, f"missing V4 cache-table evidence: {token}"

# VT-d activation is a temporary all-engine park, not a permanent engine stop:
# after verified root activation BCS0 resumes for the copy job; before restoring
# the predecessor every engine is parked again.
translated_dma = read(RUN / "kernel" / "NativeTranslatedDma.cpp")
seal = translated_dma.split("bool NativeTranslatedDma::seal()", 1)[1].split(
    "bool NativeTranslatedDma::drop()", 1
)[0]
drop = translated_dma.split("bool NativeTranslatedDma::drop()", 1)[1].split(
    "bool NativeTranslatedDma::release()", 1
)[0]
assert seal.index("fRegisters.activate(") < seal.index("fHandoff.unpark(")
assert seal.index("fHandoff.unpark(") < seal.index("record(N150_ACTIVE)")
assert "fParkAttempted=false;" in seal
assert drop.index("fHandoff.park(") < drop.index("fRegisters.restore()")
assert drop.index("fHandoff.parked(") < drop.index("fRegisters.restore()")
assert drop.index("fRegisters.restore()") < drop.index("fHandoff.unpark(")
assert "|| fCacheParkAttempted || fReturnLost) return false;" in drop
early_park = translated_dma.split("bool NativeTranslatedDma::beginReturn(", 1)[1].split(
    "bool NativeTranslatedDma::returnHeld(", 1)[0]
assert early_park.index("!r.valid(e)") < early_park.index("ParkPurpose::Restore,&r")
assert early_park.index("fHandoff.parked(") < early_park.index("fRetiredPark=true")
# TL12: both checks must bracket the one-way transition to the
# restored register image before switching the translation root.
retire_check = re.search(
    r"if\s*\(fRetiredPark\)\s*\{\s*if\s*\(!returnHeld\(e\)\)\s*return false;"
    r"\s*if\s*\(!fHandoff\.park\(fHandoff\.cookie,e,ParkPurpose::SealReturn,nullptr\)"
    r"\s*\|\|\s*!returnHeld\(e\)\)\s*\{\s*fReturnLost=true;[^{}]*return false;\s*\}\s*\}",
    re.sub(r"//[^\n]*", "", drop))
assert retire_check, "missing held checks, parked return seal or failure latch"
assert drop.index("ParkPurpose::SealReturn") < drop.index("fRegisters.restore()")
assert drop.count("ParkPurpose::SealReturn") == 1
assert "ParkPurpose::Restore,nullptr" in drop
park12 = read(RUN / "kernel" / "NativeEnginePark.cpp")
assert "(!fSealed || original())" in park12
assert "if (!fSealed) { fLost=true; return false; }" in park12
job_return = read(RUN / "CopyJob.cpp").split("if (!fLifetime.retire(", 1)[1]
assert job_return.index("fPlatform.parkRetired(") < job_return.index("fCsb.observe(") < job_return.index("if (cleanup()")
assert "if (fReturnLost ||" in job_return
assert "fCacheParkAttempted" in translated_dma.split(
    "bool NativeTranslatedDma::release()", 1
)[1]

# Cache-policy register writes can only happen through the guarded write path.
assert "fOwner.quiesced(fOwner.cookie,fEpoch)" in cache_policy
assert "if (!written || !held(fEpoch)" in cache_policy
assert "if (!snapshotTables())" in cache_policy
assert "if (!programTables())" in cache_policy
assert "!restoreTables())" in cache_policy

print("PASS: CP37-D BFS extraction validates host output prerequisites and keeps HPKG plus --after-boot copies in single relative-path bfs_shell sessions")

# Gate registration is a private kernel boot item, not an external symbol.
for part in ('apply-renku-gop.py','ScanoutGate.h','headers/private/kernel/ScanoutGate.h'):
    assert part in source, part
for header, expected in (
        ('owner/ScanoutGate.h','renku/n150/scanout-gate/v3'),
        ('owner/NativeDisplayOwner.h','generic/n150_display_owner/v7'),
        ('kernel/CandidatePlatformContract.h','generic/n150_platform_46d4_contract/v9'),
        ('kernel/CandidateBootProfile.h','generic/n150_offscreen_review/candidate_46d4_profile/v8')):
    assert '"'+expected+'"' in read(RUN/header)
    for script in ('verify-native-outputs-bcs0.sh','verify-native-outputs.sh'):
        assert "'"+expected+"'" in read(RUN/'kernel'/script)
assert 'get_boot_item(RENKU_SCANOUT_GATE_ITEM,' in read(RUN/'owner/NativeDisplayOwner.cpp')
assert 'gate->version!=kN150ScanoutVersion' in read(RUN/'owner/NativeDisplayOwner.cpp')
selector = read(RUN/'owner/ScanoutGate.h').split('#ifdef N150_DESKTOP_SESSION',1)[1]
desktop, old = selector.split('#endif',1)[0].split('#else')
for part, v in ((desktop,4),(old,3)):
    assert f'"renku/n150/scanout-gate/v{v}"' in part
    assert f'constexpr uint32_t kN150ScanoutVersion={v};' in part
assert 'kN150ScanoutVersion,sizeof(n150_scanout_gate)' in read(RUN/'boot/N150GateCore.h')
assert 'ScanoutGate.h' in read(RUN/'owner/stage-display-candidate.sh')
print("PASS CP37-D GOP service, display, platform and profile dependencies")

# TL17 native-only telemetry does not run in the Linux model. The same
# final owner/PTE/engine check must still be the last call before MMIO.
reg = read(RUN / "kernel" / "NativeGpuMmio.cpp").split(
    "bool NativeGpuMmio::reg(unsigned offset,uint32_t value)", 1)[1]
reg = reg.split("BcsBroker NativeGpuMmio::broker()", 1)[0]
before, after = reg.split("regs[(offset-kEngine)/4]=value;")
assert before.index("sampleClock()>=fWriteDeadline") < before.index("!publicationIntact(where)")
assert "system_time(" not in before.split("!publicationIntact(where)", 1)[1]
assert "system_time(" not in after.split("return regs[0x09c/4]", 1)[0]
print("PASS TL17 no native timer callback across last authorization, MMIO store and posting read")
