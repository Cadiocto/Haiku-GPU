#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Audit the extracted minimum-anyboot package after disposable QEMU boot.
# No installation, physical device, firmware write or GPU command is performed.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
guest=$(cd "${1:?pass QEMU report directory}" && pwd)
package=$(realpath "${2:?pass host package utility}")
native=$(cd "${3:?pass BCS0 native output directory}" && pwd)
hpkg="$guest/haiku.hpkg"
report="$guest/RENKU-N150-RUN002.txt"
test -s "$hpkg" && test -s "$report"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
"$package" list -p "$hpkg" >"$out/paths"

candidate=add-ons/kernel/drivers/bin/intel_extreme_n150_candidate
stock=add-ons/kernel/drivers/bin/intel_extreme
module=add-ons/kernel/generic/n150_offscreen_review
platform=add-ons/kernel/generic/n150_platform_46d4_contract
display=add-ons/kernel/generic/n150_display_owner
report_driver=add-ons/kernel/drivers/bin/n150_run002
report_app=bin/n150-report
candidate_app=bin/n150-candidate-report
accelerant=add-ons/accelerants/intel_extreme.accelerant
n150_accelerant=add-ons/accelerants/intel_extreme_n150.accelerant

require_one() {
  local path="$1"
  test "$(grep -Fxc "$path" "$out/paths")" -eq 1 || {
    echo "expected exactly one package path: $path" >&2
    exit 1
  }
}
for path in "$candidate" "$module" "$platform" "$display" "$report_driver" \
  "$report_app" "$candidate_app" "$accelerant" "$n150_accelerant"; do
  require_one "$path"
done
if grep -Fxq "$stock" "$out/paths"; then
  echo "stock graphics owner must not coexist with the candidate owner" >&2
  exit 1
fi
if grep -E 'n150_render|n150-render|n150_buffer_lab|n150-buffer-lab' "$out/paths"; then
  echo "renderer/buffer laboratory payload found in BCS0 package" >&2
  exit 1
fi

files=("$candidate" "$module" "$platform" "$display" "$report_driver" \
  "$report_app" "$candidate_app" "$accelerant" "$n150_accelerant")
"$package" extract -C "$out" "$hpkg" "${files[@]}"
cmp "$native/intel_extreme_n150_candidate" "$out/$candidate"
cmp "$native/n150_offscreen_review" "$out/$module"
cmp "$native/n150_platform_46d4_contract" "$out/$platform"
cmp "$native/n150_display_owner" "$out/$display"
cmp "$native/n150_run002" "$out/$report_driver"
cmp "$native/n150-report" "$out/$report_app"
cmp "$native/n150-candidate-report" "$out/$candidate_app"
cmp "$native/intel_extreme.accelerant" "$out/$accelerant"
cmp "$native/intel_extreme_n150.accelerant" "$out/$n150_accelerant"

expected="$here/../evidence/RC2-image.sha256"
test -s "$expected"
(
  cd "$out"
  sha256sum "$accelerant" "$n150_accelerant"
) | sed "s#  $accelerant\$#  intel_extreme.accelerant#;s#  $n150_accelerant\$#  intel_extreme_n150.accelerant#" \
  >"$out/RC2-ACCELERANTS-ACTUAL.txt"
grep -E ' (intel_extreme\.accelerant|intel_extreme_n150\.accelerant)$' "$expected" \
  >"$out/RC2-ACCELERANTS-EXPECTED.txt"
diff -u "$out/RC2-ACCELERANTS-EXPECTED.txt" "$out/RC2-ACCELERANTS-ACTUAL.txt"

grep -E '^platform_v2=loaded modules=7f live_usb=1 ' "$report"
grep -E '^pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 ' "$report"
grep -Fx 'candidate_execution=NOT_RUN' "$report"
grep -Fx 'candidate_masks submitted_mask=0 verified_mask=0' "$report"
grep -E '^(submission_enabled=0 hardware_acceleration_tested=0|probe_only submission_enabled=0 see_candidate_execution=1) blocker_code=[0-9]+$' "$report"
grep -Fx 'capture=complete' "$report"
grep -Fx 'n150_report_exit=0' "$report"
grep -Fx 'candidate_report_exit=0' "$report"
printf 'CP37D_BCS0_PACKAGE=PASS\nRC2_ACCELERANTS=2/2_IDENTICAL\nFOREIGN_GPU_SUBMISSION=0\n'
