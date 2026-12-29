#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from a checkout with the stack fix. Read data only, never load the ELFs.
set -euo pipefail
zip=${1:?pass original offline evidence ZIP from Actions 52496105059, artifact 18136559683}
hash=b7b1e4794f2c7e6dbce2d2f82692b193333920f831c70908d58c3bea6ceff3e1
[[ $(sha256sum < "$zip" | cut -d' ' -f1) = "$hash" ]] || { echo "unexpected ZIP hash" >&2; exit 1; }
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
unzip -qq "$zip" 'native/*' JAM-TARGETS.txt BCS0-NATIVE-RC2-VERIFY.log -d "$d"
grep -Fx 'NATIVE_BCS0_STACK_AUDIT=FAIL: unbounded computed branch' "$d/BCS0-NATIVE-RC2-VERIFY.log"
awk '$1=="ELF64_X86_64" && $2=="PASS" {print $3}' "$d/native/BCS0-NATIVE-INVENTORY.txt" | LC_ALL=C sort >"$d/elf.txt"
cmp "$d/JAM-TARGETS.txt" "$d/elf.txt"
[[ $(wc -l < "$d/elf.txt") = 11 ]]
grep -E ' (intel_extreme\.accelerant|intel_extreme_n150\.accelerant)$' experiments/run002/evidence/RC2-image.sha256 > "$d/rc2.txt"
[[ $(wc -l < "$d/rc2.txt") = 2 ]]
(cd "$d/native" && sha256sum -c ../rc2.txt)
python3 -B tests/run002_native_stack_test.py
python3 -B tests/run002_native_stack.py "$d/native" | tee "$d/log"
grep -Eq '^n150_render: functions=[1-9]' "$d/log"
grep -Fxq NATIVE_BCS0_STACK_AUDIT=PASS "$d/log"
echo 'REPLAY_130=PASS ELF_INVENTORY=11/11 RC2_ACCELERANTS=2/2 NATIVE_REBUILD=NOT_RUN LIVE=NOT_RUN'
