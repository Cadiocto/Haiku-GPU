#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
repo=$(realpath "${1:?repository}")
zip=$(realpath "${2:?original components 6 zip}")
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"
echo "b800705c99405c961481081de02a59a565ec1c4a3472562a5805f3b4f205a49d  $zip"| sha256sum -c -
unzip -qq "$zip"
build=c761d3b81b1aa8a0c5b7a3aad7caaa540f41bd49
grep -Fx "CANDIDATE=$build" source.txt
grep -Fx "TREE=$(git -C "$repo" rev-parse "$build^{tree}")" source.txt
grep -Fx "RUN_ID=52101728330" source.txt
grep -Fx 'ATTEMPT=1' source.txt
grep -F 'NATIVE_COMPONENTS=PASS' build.log
(cd native-components && sha256sum -c OUTPUTS.sha256)
git -C "$repo" show "$build":experiments/run002/integration/verify.py > verify.py
python3 -B verify.py native-components rechecked
cmp native-components/OUTPUTS.sha256 rechecked/OUTPUTS.sha256
echo 'PASS isolated native components #6 only, no execution'
