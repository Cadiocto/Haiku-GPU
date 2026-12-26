#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Strict post-link audit for CP37-C native rendering outputs.
set -euo pipefail

GENERATED=${1:?usage: verify-native-outputs.sh GENERATED_DIR OUTPUT_DIR}
OUT=${2:?usage: verify-native-outputs.sh GENERATED_DIR OUTPUT_DIR}
mkdir -p "$OUT"
inventory="$OUT/NATIVE-OUTPUT-INVENTORY.txt"
: > "$inventory"

targets=(
  intel_extreme
  intel_extreme.accelerant
  intel_extreme_n150.accelerant
  n150_offscreen_review
  n150_run002
  n150_platform_46d4_contract
  n150_display_owner
  n150-candidate-report
  n150_render
  n150-render-client
  app_server
)

require_symbol() {
  local name="$1" symbol="$2"
  if ! awk -v wanted="$symbol" '$5 == "GLOBAL" && $7 != "UND" && $8 == wanted { found=1 } END { exit !found }' "$OUT/$name.symbols"; then
    echo "MISSING_REQUIRED_GLOBAL_SYMBOL=$name:$symbol" >&2
    exit 1
  fi
  printf 'SYMBOL PASS %s %s\n' "$name" "$symbol" >> "$inventory"
}

require_string() {
  local name="$1" value="$2"
  if ! grep -Fq -- "$value" "$OUT/$name.strings"; then
    echo "MISSING_REQUIRED_ABI_STRING=$name:$value" >&2
    exit 1
  fi
  printf 'ABI_STRING PASS %s %s\n' "$name" "$value" >> "$inventory"
}

require_needed() {
  local name="$1" library="$2"
  if ! grep -Fq "Shared library: [$library]" "$OUT/$name.dynamic"; then
    echo "MISSING_REQUIRED_NEEDED=$name:$library" >&2
    exit 1
  fi
  printf 'NEEDED PASS %s %s\n' "$name" "$library" >> "$inventory"
}

for name in "${targets[@]}"; do
  mapfile -t matches < <(find "$GENERATED" -type f -name "$name" -print | sort)
  if [[ ${#matches[@]} -ne 1 ]]; then
    echo "EXPECTED_EXACTLY_ONE_OUTPUT name=$name count=${#matches[@]}" >&2
    printf '%s\n' "${matches[@]}" >&2
    exit 1
  fi
  f="${matches[0]}"
  file "$f" | tee "$OUT/$name.file"
  readelf -h "$f" > "$OUT/$name.elf-header"
  grep -Fq 'Class:                             ELF64' "$OUT/$name.elf-header"
  grep -Eq 'Machine:.*X86-64' "$OUT/$name.elf-header"
  readelf -Ws "$f" > "$OUT/$name.symbols"
  readelf -d "$f" > "$OUT/$name.dynamic" 2>&1 || true
  strings "$f" > "$OUT/$name.strings"
  printf '%s\n' "$f" > "$OUT/$name.path"
  cp "$f" "$OUT/$name"
  printf 'ELF64_X86_64 PASS %s\nPATH %s\n' "$name" "$f" >> "$inventory"
done

# Original Intel driver ABI and both accelerant hook ABIs.
for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
  require_symbol intel_extreme "$symbol"
done
require_symbol intel_extreme.accelerant get_accelerant_hook
require_symbol intel_extreme_n150.accelerant get_accelerant_hook

# RUN002 kernel module entry point and versioned module IDs.
require_symbol n150_offscreen_review modules
require_string n150_offscreen_review 'generic/n150_offscreen_review/v5'
require_string n150_offscreen_review 'generic/n150_offscreen_review/render_service/v1'
require_symbol n150_platform_46d4_contract modules
require_string n150_platform_46d4_contract 'generic/n150_platform_46d4_contract/v5'
require_string n150_offscreen_review 'generic/n150_offscreen_review/candidate_46d4_profile/v4'
require_string n150_offscreen_review 'generic/n150_platform_46d4_contract/v5'
require_symbol n150_display_owner modules
require_string n150_display_owner 'renku/n150/scanout-gate/v3'
require_string n150_display_owner 'generic/n150_display_owner/v6'

# The actual report driver: kernel driver entry points, not a surrogate app.
for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
  require_symbol n150_run002 "$symbol"
done
require_string n150_run002 'misc/n150_run002'

# Separate native rendering driver, user client and app_server consumer.
for symbol in api_version init_hardware init_driver uninit_driver publish_devices find_device; do
  require_symbol n150_render "$symbol"
done
require_string n150_render 'misc/n150_render'
require_symbol n150-render-client main
require_string n150-render-client '/dev/misc/n150_render'
require_needed n150-render-client libroot.so
require_symbol app_server main
require_string app_server '/dev/misc/n150_render'

repo_root="$(cd "$GENERATED/../.." && pwd)"
manifest="$repo_root/experiments/run002/render/N150-Render.PackageInfo"
if [[ ! -s "$manifest" ]]; then
  echo "MISSING_RENDER_PACKAGE_MANIFEST=$manifest" >&2
  exit 1
fi
cp "$manifest" "$OUT/N150-Render.PackageInfo"
grep -Fq 'name N150Render' "$OUT/N150-Render.PackageInfo"
printf 'PACKAGE_MANIFEST PASS N150-Render.PackageInfo\n' >> "$inventory"

# Report utility application ABI and explicit Jamfile link dependency.
require_symbol n150-candidate-report main
require_string n150-candidate-report '/dev/misc/n150_run002'
require_needed n150-candidate-report libroot.so

# The accelerant Jamfiles link the Be API library.
require_needed intel_extreme.accelerant libbe.so
require_needed intel_extreme_n150.accelerant libbe.so

printf 'NATIVE_TARGET_COUNT=%s\n' "${#targets[@]}" | tee -a "$inventory"
printf 'NATIVE_ELF_ABI=ELF64_X86_64\nNATIVE_SYMBOL_ABI=PASS\nNATIVE_DEPENDENCIES=PASS\n' >> "$inventory"
