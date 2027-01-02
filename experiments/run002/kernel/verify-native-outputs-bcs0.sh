#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Strict ELF/ABI audit for the CP37-D BCS0-only native targets.
set -euo pipefail
GENERATED=${1:?usage: verify-native-outputs-bcs0.sh GENERATED_DIR OUTPUT_DIR}
OUT=${2:?usage: verify-native-outputs-bcs0.sh GENERATED_DIR OUTPUT_DIR}
mkdir -p "$OUT"
self=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$self/../../.." && pwd)
inventory="$OUT/BCS0-NATIVE-INVENTORY.txt"
: >"$inventory"

targets=(
  intel_extreme.accelerant
  intel_extreme_n150.accelerant
  intel_extreme_n150_candidate
  n150_offscreen_review
  n150_run002
  n150_platform_46d4_contract
  n150_display_owner
  n150-report
  n150-candidate-report
)

if [[ ${TL17_JOINED:-0} == 1 ]]; then
  targets+=(n150_render)
fi
if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
  targets+=(n150_desktop_run)
fi
if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then
  test "${N150_CHECK_DESKTOP:-0}" = 1
  targets+=(n150_suite_report)
fi

require_symbol() {
  local name="$1" symbol="$2"
  awk -v wanted="$symbol" '$5 == "GLOBAL" && $7 != "UND" && $8 == wanted { found=1 } END { exit !found }' \
    "$OUT/$name.symbols" || { echo "MISSING_SYMBOL=$name:$symbol" >&2; exit 1; }
  printf 'SYMBOL PASS %s %s\n' "$name" "$symbol" >>"$inventory"
}
require_string() {
  local name="$1" value="$2"
  grep -Fq -- "$value" "$OUT/$name.strings" || { echo "MISSING_STRING=$name:$value" >&2; exit 1; }
  printf 'STRING PASS %s %s\n' "$name" "$value" >>"$inventory"
}
require_needed() {
  local name="$1" library="$2"
  grep -Fq "Shared library: [$library]" "$OUT/$name.dynamic" \
    || { echo "MISSING_NEEDED=$name:$library" >&2; exit 1; }
  printf 'NEEDED PASS %s %s\n' "$name" "$library" >>"$inventory"
}
# The kernel is produced by @minimum-anyboot, outside the nine add-on
# targets. Hash the revision-stamped image that should be in haiku.hpkg.
release="$GENERATED/objects/haiku/x86_64/release"
kernel="$release/system/kernel/revisioned/kernel_x86_64"
test -s "$kernel" && test -f "$kernel" || {
  echo "Missing revision-stamped kernel: $kernel" >&2
  exit 1
}
(cd "$(dirname "$kernel")" && sha256sum kernel_x86_64) >"$OUT/KERNEL-SHA256"
cat "$OUT/KERNEL-SHA256"
native_tree="$GENERATED/objects/haiku/x86_64/release/add-ons"
test -d "$native_tree"
for name in "${targets[@]}"; do
  tree=$native_tree
  if [[ $name == n150_desktop_run ]]; then tree=$release/servers/app; fi
  if [[ $name == n150_suite_report ]]; then tree=$release/bin/n150_va_check; fi
  mapfile -t matches < <(find "$tree" -type f -name "$name" -print | sort)
  if [[ ${#matches[@]} -ne 1 ]]; then
    echo "EXPECTED_EXACTLY_ONE_OUTPUT name=$name count=${#matches[@]}" >&2
    printf '%s\n' "${matches[@]}" >&2
    exit 1
  fi
  f="${matches[0]}"
  file "$f" | tee "$OUT/$name.file"
  readelf -h "$f" >"$OUT/$name.elf-header"
  grep -Fq 'Class:                             ELF64' "$OUT/$name.elf-header"
  grep -Eq 'Machine:.*X86-64' "$OUT/$name.elf-header"
  readelf -Ws "$f" >"$OUT/$name.symbols"
  readelf -d "$f" >"$OUT/$name.dynamic" 2>&1 || true
  strings "$f" >"$OUT/$name.strings"
  printf '%s\n' "$f" >"$OUT/$name.path"
  cp "$f" "$OUT/$name"
  printf 'ELF64_X86_64 PASS %s\nPATH %s\n' "$name" "$f" >>"$inventory"
done
for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
  require_symbol intel_extreme_n150_candidate "$symbol"
done
require_symbol intel_extreme.accelerant get_accelerant_hook
require_symbol intel_extreme_n150.accelerant get_accelerant_hook

require_symbol n150_offscreen_review modules
require_string n150_offscreen_review 'generic/n150_offscreen_review/v5'
if [[ ${TL17_JOINED:-0} == 1 ]]; then
  require_symbol n150_offscreen_review gN150RenderService
  if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
    for target in n150_offscreen_review intel_extreme_n150_candidate n150_render; do
      require_string "$target" 'generic/n150_offscreen_review/render_service/v7'
      if grep -Eq 'render_service/v[0-68-9]|tl17_service build=' "$OUT/$target.strings"; then
        echo "mixed diagnostic and desktop services in $target" >&2
        exit 1
      fi
    done
    if grep -Fq 'N150 CPU frame mailbox' "$OUT/n150_offscreen_review.strings"; then
      echo 'obsolete duplicate desktop snapshot' >&2
      exit 1
    fi
    require_string n150_offscreen_review 'N150 CPU frame verification'
    require_string n150_offscreen_review 'N150 Iris private VM'
    require_string n150_render 'generic/n150_offscreen_review/media_port/v1'
    require_string n150_offscreen_review 'generic/n150_offscreen_review/media_port/v1'
    require_string n150_offscreen_review 'generic/n150_offscreen_review/iris_authority/v1'
    require_string n150_offscreen_review 'generic/n150_offscreen_review/media_authority/v1'
    require_string n150_offscreen_review 'generic/n150_offscreen_review/vcs_avc_idr/v3'
    for marker in 'N150_RCS_DRAW rc=' 'N150_VCS_IDR rc=' 'renku/n150/rcs-grant/v1' \
        'renku/n150/vcs-grant/v1' 'N150_BOARD_BIND gen=' 'N150_IRIS_FILE gen=' \
        'N150_RCS_IRIS gen=' 'N150_IRIS_RETURN gen=' 'N150_VCS_SAMPLE gen='; do
      require_string n150_offscreen_review "$marker"
    done
    for target in n150_offscreen_review n150_platform_46d4_contract; do
      require_string "$target" 'generic/n150_platform_46d4_contract/peer/v3'
    done
    if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then
      for marker in 'N150_RAM_FRAME ' 'N150 app_server RAM' ram_clone ram_start ram_bind ram_stop ram_resume; do
        require_string intel_extreme_n150_candidate "$marker"
      done
      if grep -Fq 'N150 scanout' "$OUT/intel_extreme_n150_candidate.strings"; then exit 1; fi
    else
      require_string intel_extreme_n150_candidate 'desktop_start'
      require_string intel_extreme_n150_candidate 'desktop_bind'
    fi
  else
    require_string n150_offscreen_review 'generic/n150_offscreen_review/render_service/v3'
    require_string n150_offscreen_review 'tl17_service build='
    require_string n150_render 'generic/n150_offscreen_review/render_service/v3'
  fi
  require_string n150_render 'misc/n150_render'
  for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
    require_symbol n150_render "$symbol"
  done
  if [[ ${N150_CHECK_DESKTOP:-0} != 1 ]] && grep -Eq 'RcsStage|/peer/v[0-9]|N150_RCS_DRAW|N150_VCS_IDR' "$OUT/n150_offscreen_review.strings"; then
    echo 'desktop-only engine in diagnostic profile' >&2
    exit 1
  fi
  if grep -Eq 'render_service/v[012]|misc/n150_render|Run002Rcs' "$OUT/n150_offscreen_review.strings"; then
    echo 'mixed or stale joined service payload' >&2
    exit 1
  fi
elif grep -Eq 'render_service/v[0-9]|misc/n150_render|NativeRenderService|RcsStage|Run002Rcs' \
  "$OUT/n150_offscreen_review.strings"; then
  echo "non-BCS0 payload found in n150_offscreen_review" >&2
  exit 1
fi
require_symbol n150_platform_46d4_contract modules
require_string n150_platform_46d4_contract 'generic/n150_platform_46d4_contract/report/v3'
require_string n150_platform_46d4_contract 'generic/n150_platform_46d4_contract/v9'
require_string n150_offscreen_review 'generic/n150_offscreen_review/candidate_46d4_profile/v8'
require_string n150_offscreen_review 'generic/n150_platform_46d4_contract/v9'
if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
  test "${TL17_JOINED:-0}" == 1
  require_string intel_extreme_n150_candidate 'generic/n150_display_owner/v9'
  require_string n150_display_owner 'generic/n150_display_owner/v9'
  require_string n150_display_owner 'renku/n150/scanout-gate/v4'
  require_string n150_display_owner 'renku/n150/cpu-display/v2'
else
  require_string intel_extreme_n150_candidate 'generic/n150_display_owner/v7'
  require_string n150_display_owner 'generic/n150_display_owner/v7'
  require_string n150_display_owner 'renku/n150/scanout-gate/v3'
fi
require_symbol n150_display_owner modules
require_string n150_display_owner 'renku/n150/ggtt-gate/v4'
require_string n150_offscreen_review 'renku/n150/ggtt-gate/v4'
require_string n150_platform_46d4_contract 'renku/n150/ggtt-gate/v4'
for name in n150_display_owner n150_offscreen_review n150_platform_46d4_contract; do
  if grep -Eq 'renku/n150/ggtt-gate/v[23]' "$OUT/$name.strings"; then
    echo "STALE_GGTT_ABI=$name" >&2
    exit 1
  fi
done
require_string n150_offscreen_review 'n150_windows allowed='
require_string n150_offscreen_review 'search_deadline'
for name in intel_extreme_n150_candidate n150_offscreen_review n150_run002; do
  require_string "$name" 'renku/n150/session/v1'
done
require_string n150_offscreen_review 'n150_grant source='
require_string n150_offscreen_review 'n150_scan4 z='
require_string n150_offscreen_review 'n150_proof load='
source_sha=$(git -C "$repo" rev-parse --verify 'HEAD^{commit}')
test "${GITHUB_SHA:-$source_sha}" = "$source_sha"
require_string n150_offscreen_review "n150_origin tl=15 build=$source_sha sample="
require_string n150_offscreen_review 'gt=%u%02u%08x ctl=%u%02u%08x end'
require_string n150_offscreen_review 'gt_fault'
require_string n150-candidate-report 'gt_fault'
require_string n150-candidate-report "candidate_telemetry=15 build=$source_sha sid="
require_string n150_offscreen_review 'generic/n150_offscreen_review/candidate_m2/v2'
require_string n150_run002 'generic/n150_offscreen_review/candidate_m2/v2'
require_string n150-candidate-report "candidate_m2_v3=valid build=$source_sha sid="
require_string n150-candidate-report "candidate_m2_v3=NOT_RUN build=$source_sha"
require_string n150-candidate-report 'm2_job='
require_string n150-candidate-report 'cpu_scene=%s frame_ram=%s'
require_string n150_offscreen_review 'publication_post_check_us='
require_string n150_offscreen_review "tl17_scope begin build=$source_sha session="
require_string n150_offscreen_review "tl17_scope end build=$source_sha session="
for op in fill_a_x copy_a_b fill_a_y batch4; do
  require_string n150-candidate-report "$op"
done
require_string n150_offscreen_review 'n150_submission mode='
require_string n150_offscreen_review 'legacy_unsupported'
require_string n150_offscreen_review 'generic/n150_offscreen_review/candidate_submission/v1'
require_string n150_run002 'generic/n150_offscreen_review/candidate_submission/v1'
require_string n150-candidate-report 'submission_v1=valid sid='
require_string n150_offscreen_review 'n150_range ordinal='
require_string n150-candidate-report 'candidate_session_v1='
require_string n150_offscreen_review 'pte_original'
for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
  require_symbol n150_run002 "$symbol"
done
require_string n150_run002 'misc/n150_run002'
require_symbol n150-report main
require_needed n150-report libbe.so
require_symbol n150-candidate-report main
require_string n150-candidate-report '/dev/misc/n150_run002'
require_needed n150-candidate-report libroot.so
if [[ ${N150_CHECK_DESKTOP:-0} == 1 ]]; then
  require_symbol n150_desktop_run main
  require_needed n150_desktop_run libbe.so
  require_needed n150_desktop_run libroot.so
  python3 -B "$self/../app_server/verify-desktop-run.py" "$OUT/n150_desktop_run" \
    "$release/servers/app/app_server" --native-dir "$OUT" | tee "$OUT/DESKTOP-RUN-ELF.txt"
  if [[ ${N150_RAM_PROFILE:-0} == 1 ]]; then
    require_symbol n150_suite_report main
    require_needed n150_suite_report libroot.so
    for marker in activate.log restore.log returnview.log keepactive.log keepback.log; do
      require_string n150_suite_report "$marker"
    done
    TL18_PROFILE=1 python3 -B "$self/../app_server/verify-desktop-session.py" \
      "$release/servers/app/app_server" --ram-profile | tee "$OUT/RAM-DESKTOP-ELF.txt"
  fi
  # Bind both sides of the temporary port protocol to their final HPKG paths.
  (cd "$release/servers/app" && sha256sum n150_desktop_run app_server) \
    | awk '{ print $1 "  " ($2 == "app_server" ? "servers/" : "bin/") $2 }' >"$OUT/DESKTOP-RUN.sha256"
fi

# The untouched RC2 accelerant payloads must be byte-identical.
expected="$repo/experiments/run002/evidence/RC2-image.sha256"
test -s "$expected"
(cd "$OUT" && sha256sum intel_extreme.accelerant intel_extreme_n150.accelerant) \
  >"$OUT/RC2-ACCELERANT-SHA256.txt"
grep -E ' (intel_extreme\.accelerant|intel_extreme_n150\.accelerant)$' "$expected" \
  >"$OUT/RC2-ACCELERANT-EXPECTED.txt"
diff -u "$OUT/RC2-ACCELERANT-EXPECTED.txt" "$OUT/RC2-ACCELERANT-SHA256.txt"

# The stock RC2 kernel driver is not built or packaged in this candidate.
if printf '%s\n' "${targets[@]}" | grep -Fxq intel_extreme; then
  echo "stock intel_extreme must not be in the BCS0 target set" >&2
  exit 1
fi

# Record target membership and reject accidental renderer/RCS artifacts
# inside the dedicated candidate module source/output.
for forbidden in n150_render n150-render-client n150_buffer_lab n150-buffer-lab-smoke; do
  if grep -Fq "$forbidden" "$repo/experiments/run002/kernel/Jamfile.bcs0"; then
    echo "FORBIDDEN_TARGET_IN_BCS0_JAMFILE=$forbidden" >&2
    exit 1
  fi
done
python3 "$repo/tests/run002_native_stack.py" "$OUT" | tee "$OUT/BCS0-NATIVE-STACK.txt"

printf 'NATIVE_TARGET_COUNT=%s\nNATIVE_ELF_ABI=ELF64_X86_64\nRC2_ACCELERANTS=2/2_IDENTICAL\n' \
  "${#targets[@]}" | tee -a "$inventory"
printf 'CP37D_BCS0_NATIVE_OUTPUTS=PASS\n'
