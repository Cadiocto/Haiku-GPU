#!/bin/bash
# SPDX-License-Identifier: MIT
# Read packages and the completed native guest report. No installation.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
guest=$(cd "${1:?pass QEMU report directory}" && pwd)
package=$(realpath "${2:?pass host package utility}")
candidate=$(realpath "${3:?pass linked experimental graphics driver}")
generic=$(realpath "${4:?pass linked experimental VT-d/BCS module}")
stock=$(realpath "${5:?pass original RC2 kernel driver archived separately}")
platform=${6:-}
if [[ -n "$platform" ]]; then platform=$(realpath "$platform"); fi
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
hpkg="$guest/haiku.hpkg"
report="$guest/RENKU-N150-RUN002.txt"
"$package" list -p "$hpkg" >"$out/paths"
old=add-ons/kernel/drivers/bin/intel_extreme
new=add-ons/kernel/drivers/bin/intel_extreme_n150_candidate
module=add-ons/kernel/generic/n150_offscreen_review
a=add-ons/accelerants/intel_extreme.accelerant
n=add-ons/accelerants/intel_extreme_n150.accelerant
if [[ $(grep -Fxc "$new" "$out/paths") != 1 ]] || grep -Fxq "$old" "$out/paths"; then
	printf '%s\n' 'Refused: expected exactly one candidate driver and no stock kernel owner' >&2
	exit 1
fi
files=("$new" "$module" "$a" "$n" bin/n150-candidate-report)
provider=add-ons/kernel/generic/n150_platform_46d4_contract
if [[ -n "$platform" ]]; then
	test "$(grep -Fxc "$provider" "$out/paths")" = 1
	files+=("$provider")
fi
"$package" extract -C "$out" "$hpkg" "${files[@]}"
if [[ -n "$platform" ]]; then
	cmp "$platform" "$out/$provider"
	grep -E '^platform_v2=loaded modules=7f live_usb=1 ' "$report"
fi
test -s "$out/bin/n150-candidate-report"
cmp "$candidate" "$out/$new"
cmp "$generic" "$out/$module"
for file in "$stock" "$out/$a" "$out/$n"; do
	printf '%s  %s\n' "$(sha256sum "$file" | cut -d' ' -f1)" "${file##*/}"
done | diff -u "$here/../evidence/RC2-image.sha256" -
grep -Fx 'candidate_execution=NOT_RUN' "$report"
grep -E '^pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 ' "$report"
grep -E '^(submission_enabled=0 hardware_acceleration_tested=0|probe_only submission_enabled=0 see_candidate_execution=1) blocker_code=[0-9]+$' "$report"
grep -Fx 'capture=complete' "$report"
printf '%s\n' 'PASS: only the candidate kernel driver; both RC2 accelerants unchanged; no submission'
