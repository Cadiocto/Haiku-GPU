#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Recheck five original GitHub archives. No guest program is executed.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
root=$(cd "$(dirname "$0")/../../.." && pwd -P)
receipt=$(realpath "${1:?directory containing artifacts/}")
d="$root/experiments/run002/evidence/TL12-REPLAY"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
live="$receipt/artifacts/live.zip"
diag="$receipt/artifacts/diagnostics.zip"
iso="$tmp/RenkuOS-N150-BCS0-Live.iso"
sha=1fc967a3e32f2faba25226fc45d267890d91b14f
id=52102619739
cp -R "$d/offline" "$tmp/replay"
cp -R "$d/105" "$tmp/logs"
mkdir "$tmp/source"
git -C "$root" archive "$sha" | tar -xf - -C "$tmp/source"
cmp "$tmp/replay/run002_native_stack.py" "$tmp/source/tests/run002_native_stack.py"
cd "$tmp"
p() { python3 -B "replay/$1.py" "${@:2}"; }
echo "0f14bff441e439789e20f91857fc6705a88a024b30b2856f37dc2c7aee34251e  $receipt/artifacts/diagnostics104.zip" | sha256sum -c -
p check-run logs/run.json logs/artifacts.json "$diag"
p verify-live "$live" "$diag" "$sha" "$id"
unzip -p "$live" RenkuOS-N150-BCS0-Live.iso >"$iso"
echo "43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab  $iso" | sha256sum -c -
test "$(stat -c %s "$iso")" = 323813376
p verify-live-extra "$live" "$diag" "$iso" "$sha" "$id" 105 --github logs/run.json logs/artifacts.json
p test-verify-live-extra replay/verify-live.py
p check-loader "$iso" "$diag"
p verify-native "$diag"
p closure "$iso"
for n in 6 7; do
    zip="$receipt/artifacts/components$n.zip"
    bash "$d/verify-components-$n.sh" "$root" "$zip"
    p closure "$iso" "$zip"
done
python3 -B source/experiments/run002/boot/check-live-closure.py "$iso"
p inspect-image "$iso" "$diag" --source source --keep extracted
p seal extracted
bash replay/layout.sh source
for check in abi07 linkage literals arguments return-proof submission-proof test-submission-proof; do
    p "$check" "$diag"
done
if p arguments "$receipt/artifacts/diagnostics104.zip" >old.log 2>&1; then
    echo "Old input was accepted" >&2
    exit 1
fi
grep -Fq "AssertionError: ('launch', 'checkPrepare'," old.log
echo 'TL12 ISO 105 REPLAY PASS. NO BOOT. NO HARDWARE RESULT.'
