#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Static HPKG membership/content and RC2 baseline verification only.
# Guest reports are validated exclusively by check-guest-bcs0.sh.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
hpkg=$(realpath "${1:?usage: check-candidate-package-bcs0.sh HPKG PACKAGE_TOOL NATIVE_DIR RC2_BASELINE_DIR EVIDENCE_DIR}")
package=$(realpath "${2:?pass package utility}")
native=$(cd "${3:?pass BCS0 native output directory}" && pwd)
baseline=$(cd "${4:?pass extracted immutable RC2 baseline artifact directory}" && pwd)
evidence_dir="${5:?pass evidence output directory}"
mkdir -p "$evidence_dir"
evidence=$(cd "$evidence_dir" && pwd)
manifest="$here/../evidence/RC2-image.sha256"

test -s "$hpkg"
test -x "$package"
test -s "$manifest"
for name in intel_extreme intel_extreme.accelerant intel_extreme_n150.accelerant; do
	mapfile -t matches < <(find "$baseline" -type f -name "$name" -print | sort)
	if [[ ${#matches[@]} -ne 1 || ! -s "${matches[0]}" ]]; then
		echo "RC2 baseline must contain exactly one nonempty $name" >&2
		exit 1
	fi
	cp "${matches[0]}" "$evidence/$name.baseline"
done

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
"$package" list -p "$hpkg" >"$evidence/HPKG-PATHS.txt"

candidate=add-ons/kernel/drivers/bin/intel_extreme_n150_candidate
module=add-ons/kernel/generic/n150_offscreen_review
platform=add-ons/kernel/generic/n150_platform_46d4_contract
display=add-ons/kernel/generic/n150_display_owner
report_driver=add-ons/kernel/drivers/bin/n150_run002
report_app=bin/n150-report
candidate_app=bin/n150-candidate-report
accelerant=add-ons/accelerants/intel_extreme.accelerant
n150_accelerant=add-ons/accelerants/intel_extreme_n150.accelerant
app_server=servers/app_server
desktop_run=bin/n150_desktop_run

require_one() {
	local path="$1"
	test "$(grep -Fxc "$path" "$evidence/HPKG-PATHS.txt")" -eq 1 || {
		echo "expected exactly one package member: $path" >&2
		exit 1
	}
}
require_one kernel_x86_64
for path in apps/MediaPlayer servers/media_server servers/media_addon_server add-ons/media/mixer.media_addon \
    runtime_loader lib/libroot.so lib/libgame.so lib/libmail.so lib/libmedia.so \
    lib/libscreensaver.so servers/input_server add-ons/input_server/devices/keyboard \
    add-ons/input_server/devices/mouse add-ons/input_server/filters/screen_saver \
    bin/screen_blanker data/launch/system data/user_launch/user \
    boot/first-login/default_deskbar_items.sh boot/SetupEnvironment; do
    require_one "$path"
done
require_one add-ons/kernel/bus_managers/agp_gart
if grep -Eq '^add-ons/kernel/busses/agp_gart/.+' "$evidence/HPKG-PATHS.txt"; then
	echo "competing aperture backend in candidate HPKG" >&2
	exit 1
else
	test "$?" -eq 1
fi
printf 'BCS0_AGP_MANAGER=PRESENT\nBCS0_GART_BACKEND=ABSENT\n'
for path in "$candidate" "$module" "$platform" "$display" "$report_driver" \
	"$report_app" "$candidate_app" "$accelerant" "$n150_accelerant" "$app_server"; do
	require_one "$path"
done

# Haiku installs one binary and a dev/graphics link to that binary.
# A second file with identical bytes or a link outside the extracted tree
# is not an alias of this owner.
alias_path=add-ons/kernel/drivers/dev/graphics/intel_extreme_n150_candidate
require_one "$alias_path"
while IFS= read -r path; do
	case "$path" in
		"$candidate"|"$alias_path") ;;
		add-ons/kernel/drivers/*/intel_extreme*)
			echo "unexpected Intel owner or alias: $path" >&2
			exit 1 ;;
	esac
done <"$evidence/HPKG-PATHS.txt"
if grep -Eq '(^|/)intel_extreme$' "$evidence/HPKG-PATHS.txt"; then
	echo "stock intel_extreme kernel owner must remain outside candidate HPKG" >&2
	exit 1
fi
render=add-ons/kernel/drivers/bin/n150_render
render_alias=add-ons/kernel/drivers/dev/misc/n150_render
while IFS= read -r path; do
    if [[ ${path,,} =~ n150[_-]desktop[_-]run ]]; then
        if [[ ${N150_CHECK_DESKTOP:-0} == 1 && $path == "$desktop_run" ]]; then continue; fi
        echo "unexpected desktop command: $path" >&2
        exit 1
    fi
    if [[ ${TL17_JOINED:-0} == 1 && ( $path == "$render" || $path == "$render_alias" ) ]]; then
        continue
    fi
    if [[ ${path,,} =~ n150[_-](render|buffer|media)|nativerenderadapter|n150renderadapter|run002rcs|pinnedrcsmemory|nativercsggtt|bufferlabdriver ]]; then
        echo "unexpected renderer, RCS or laboratory payload: $path" >&2
        exit 1
    fi
done <"$evidence/HPKG-PATHS.txt"
# N150RenderAdapter must only be linked inside app_server.
files=(kernel_x86_64 "$app_server" "$candidate" "$alias_path" "$module" "$platform" "$display" "$report_driver" \
	"$report_app" "$candidate_app" "$accelerant" "$n150_accelerant")
if [[ ${TL17_JOINED:-0} == 1 ]]; then
    require_one "$render"
    require_one "$render_alias"
    files+=("$render" "$render_alias")
fi
if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
    require_one apps/Terminal
    require_one "$desktop_run"
    files+=("$desktop_run")
    if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then
        require_one data/n150-test/n150_suite_report
        files+=(data/n150-test/n150_suite_report)
    fi
fi
"$package" extract -C "$out" "$hpkg" "${files[@]}"
if [[ ${TL17_JOINED:-0} == 1 ]]; then
    test -f "$out/$render" && test ! -L "$out/$render" || exit 1
    test -L "$out/$render_alias"
    [[ "$(readlink "$out/$render_alias")" != /* ]]
    test "$(realpath -e "$out/$render_alias")" = "$out/$render"
    cmp "$native/n150_render" "$out/$render"
    if [[ ${N150_CHECK_DESKTOP:-0} != 1 ]]; then
        echo "LIVE_RENDER_DRIVER=V3_MATCH"
    fi
fi
test -f "$out/$candidate"
test ! -L "$out/$candidate"
test -L "$out/$alias_path"
[[ "$(readlink "$out/$alias_path")" != /* ]]
test "$(realpath -e "$out/$alias_path")" = "$out/$candidate"
cmp "$native/intel_extreme_n150_candidate" "$out/$candidate"
cmp "$native/n150_offscreen_review" "$out/$module"
cmp "$native/n150_platform_46d4_contract" "$out/$platform"
cmp "$native/n150_display_owner" "$out/$display"
# This verifies static package membership only, never boot-time registration.
test -s "$native/KERNEL-SHA256"
python3 -B "$here/check-gop-kernel.py" "$out/kernel_x86_64" \
    "$native/KERNEL-SHA256" | tee "$evidence/GOP-KERNEL-STATIC.txt"
cmp "$native/n150_run002" "$out/$report_driver"
cmp "$native/n150-report" "$out/$report_app"
cmp "$native/n150-candidate-report" "$out/$candidate_app"
cmp "$native/intel_extreme.accelerant" "$out/$accelerant"
cmp "$native/intel_extreme_n150.accelerant" "$out/$n150_accelerant"

expected_stock=$(awk '$2=="intel_extreme"{print $1}' "$manifest")
expected_accel=$(awk '$2=="intel_extreme.accelerant"{print $1}' "$manifest")
expected_n150=$(awk '$2=="intel_extreme_n150.accelerant"{print $1}' "$manifest")
test -n "$expected_stock" && test -n "$expected_accel" && test -n "$expected_n150"
actual_stock=$(sha256sum "$evidence/intel_extreme.baseline" | cut -d' ' -f1)
actual_accel=$(sha256sum "$out/$accelerant" | cut -d' ' -f1)
actual_n150=$(sha256sum "$out/$n150_accelerant" | cut -d' ' -f1)
test "$actual_stock" = "$expected_stock"
test "$actual_accel" = "$expected_accel"
test "$actual_n150" = "$expected_n150"

{
	printf '%s  %s\n' "$actual_stock" "RC2-baseline/intel_extreme"
	printf '%s  %s\n' "$actual_accel" "$accelerant"
	printf '%s  %s\n' "$actual_n150" "$n150_accelerant"
} >"$evidence/RC2-BASELINE-COMPARISON.txt"
cmp "$evidence/RC2-BASELINE-COMPARISON.txt" <(
	printf '%s  %s\n' "$expected_stock" "RC2-baseline/intel_extreme"
	printf '%s  %s\n' "$expected_accel" "$accelerant"
	printf '%s  %s\n' "$expected_n150" "$n150_accelerant"
)
if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
    test "${TL17_JOINED:-0}" == 1
    test "${TL17_DESKTOP:-0}" == 1
    python3 -B "$here/check-desktop-ledger.py" "$out/$module" "$out/$platform" | tee "$evidence/DESKTOP-LEDGER-ELF.txt"
    ram_args=()
    if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then ram_args=(--ram-profile); fi
    python3 -B "$here/../app_server/verify-desktop-session.py" "$out/$app_server" "${ram_args[@]}" | tee "$evidence/DESKTOP-ELF.txt"
    (cd "$out" && sha256sum --quiet -c "$native/DESKTOP-RUN.sha256")
    cmp "$native/n150_desktop_run" "$out/$desktop_run"
    if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then
        cmp "$native/n150_suite_report" "$out/data/n150-test/n150_suite_report"
    fi
    python3 -B "$here/../app_server/verify-desktop-run.py" "$out/$desktop_run" "$out/$app_server" \
        --hpkg "$hpkg" | tee "$evidence/DESKTOP-RUN-ELF.txt"
    (cd "$out" && sha256sum "$desktop_run" "$app_server") >"$evidence/DESKTOP-RUN.sha256"
    cmp "$native/DESKTOP-RUN.sha256" "$evidence/DESKTOP-RUN.sha256"
    echo "LIVE_RENDER_DRIVER=V7_MATCH"
    printf 'APP_SERVER=TL18_FRAME_CLIENT GPU=NOT_RUN\n'
elif [[ ${TL17_DESKTOP:-0} == 1 ]]; then
    if grep -aFq '/boot/system/bin/n150_desktop_run' "$out/$app_server"; then
        echo 'desktop request handler in diagnostic app_server' >&2
        exit 1
    fi
    python3 -B "$here/verify-live-desktop.py" "$out/$app_server" | tee "$evidence/DESKTOP-ELF.txt"
    printf 'APP_SERVER=TL17_QUEUE_CPU_FALLBACK\n'
else
    printf 'APP_SERVER=PRESERVED\n'
fi
printf 'CP37D_STATIC_PACKAGE=PASS\nSTOCK_KERNEL_DRIVER_IN_HPKG=ABSENT\nRC2_BASELINE=3/3_MATCHED\n'
