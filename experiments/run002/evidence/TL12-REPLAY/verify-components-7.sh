#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
repo=$(realpath "${1:?repository}")
zip=$(realpath "${2:?original components 7 zip}")
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"
echo "89a108402ae0a354e2717176dae6d37cd8e39cc6302a8e3065a900137835128a  $zip"| sha256sum -c -
unzip -qq "$zip"
build=9f9f70d29a0f0574b4690e1c3d573a9acf834785
grep -Fx "CANDIDATE=$build" source.txt
grep -Fx "TREE=$(git -C "$repo" rev-parse "$build^{tree}")" source.txt
grep -Fx "RUN_ID=52105653423" source.txt
grep -Fx 'ATTEMPT=1' source.txt
grep -F 'NATIVE_COMPONENTS=PASS' build.log
(cd native-components && sha256sum -c OUTPUTS.sha256)
git -C "$repo" show "$build":experiments/run002/integration/verify.py > verify.py
python3 -B verify.py native-components rechecked
cmp native-components/OUTPUTS.sha256 rechecked/OUTPUTS.sha256
grep -Fx 'NATIVE_MEDIA_LINK=PASS' native-components/BUILD.txt
grep -Fx 'TARGET_PROGRAMS_EXECUTED=0' native-components/BUILD.txt
grep -Fx 'IMAGE=EXCLUDED' native-components/BUILD.txt
(cd native-components/media && sha256sum -c MEDIA.sha256)
git -C "$repo" show "$build":experiments/run002/integration/verify-media.py > verify-media.py
python3 -B verify-media.py native-components/media | tee checked-media.log
cmp native-components/media/verify.txt checked-media.log
grep -Fx 'intel/libva=217da1c28336d6a7e9c0c4cb8f1c303968a675f1' native-components/media/inputs.txt
grep -Fx 'FFmpeg/FFmpeg=a44ab44236a99ae26594fb3e14fe0c956210673d' native-components/media/inputs.txt
echo 'PASS isolated native components #7 and media, no execution'
