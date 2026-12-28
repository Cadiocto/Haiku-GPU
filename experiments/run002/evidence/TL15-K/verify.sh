#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run in a full Git checkout with the unmodified Actions archives.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE PYTHONPATH
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(git -C "$here" rev-parse --show-toplevel)
current=$(realpath -e "${1:?original components 11 ZIP}")
previous=$(realpath -e "${2:?original components 10 ZIP}")
(cd "$here" && sha256sum --quiet -c SHA256SUMS.txt)
printf '%s  %s\n' 4c1e08288cc0266e4a47ca76da648ac8580e437ee4f91d877a7051a6aedeb5ad "$current" \
	7f4f6aec3793dbc849af4089281f1255642a8d3dcf230fd21f73f84f305c7fd9 "$previous" | sha256sum -c -
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
cd "$t"
mkdir receipts
cp "$here"/ci/component-*.json receipts/
ln -s "$current" receipts/components.zip
bash "$here/../TL15-114/offline/replay.sh" "$repo" "$t/receipts" "$t/recheck" --components-only
for f in component-identity component-edges component-elf; do cmp "$here/$f.log" "recheck/$f.log"; done
unzip -q "$previous" -d baseline
unzip -q "$current" -d candidate
n=candidate/native-components
for key in MODULE_REFS TL12_RETURN_EXTRA; do
	xzcat "$here/host/$key.log.xz" | cmp - "$n/$key.log"
done
cmp "$here/host/SURFACE_HOST.log" "$n/SURFACE_HOST.log"
test "$(grep -c '^PASS TL15 CPU desktop 4 guarded cases' "$n/SURFACE_HOST.log")" = 2
grep -F 'PASS RCS staged host archive: 39-bit limit refusal, 34 high DMA contexts, 442 PPGTT walks' "$n/SURFACE_HOST.log"
grep -F 'PASS MediaPlayer queue horizon, 4 drops, 3 seek flushes, offline, 8/8 recycled once' "$n/SURFACE_HOST.log"
grep -F 'PASS queue horizon 28561 keys, 371293 starts, outputs stable on refusal' "$n/FULL_HOST.log"
python3 -B "$here/queue-elf.py" baseline/native-components/media/MediaPlayer --baseline | cmp "$here/queue10.log" -
python3 -B "$here/queue-elf.py" "$n/media/MediaPlayer" | cmp "$here/queue11.log" -
bash "$here/replay-player.sh" "$repo" baseline/native-components/media --baseline
bash "$here/replay-player.sh" "$repo" "$n/media"
echo 'PASS TL15-K host, source and static native artifact checks. Hardware untested.'
