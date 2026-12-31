#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
repo=$(realpath "$1")
pin=$(realpath "$2")
native=$(realpath "$3")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
run="$repo/experiments/run002"
mkdir -p "$work/os/src/servers"
cp -R "$pin/src/servers/app" "$work/os/src/servers/"
unset TL18_LATE_ROTATION TL18_PROFILE
python3 -B "$run/boot/stage-live-desktop.py" "$work/os" "$work/desktop.sha256"
python3 -B "$run/app_server/stage-desktop-session.py" "$work/os" "$work/desktop.sha256"
TL18_PROFILE=1 python3 -B "$run/app_server/stage-desktop-run.py" "$work/os" "$work/desktop.sha256"
cmp "$work/desktop.sha256" "$native/native-desktop/desktop.sha256"
(cd "$work/os" && sha256sum --quiet -c "$work/desktop.sha256")
echo "DESKTOP_MATCH $(wc -l < "$work/desktop.sha256")/32"
cp -r "$work/os" "$work/before"
(cd "$work/before" && git apply -R --unidiff-zero "$run/app_server/desktop-rotation-transaction.patch")
cpp=src/servers/app/drawing/interface/local/AccelerantHWInterface.cpp
python3 -B "$repo/tests/run002-verified-compositor/check-rotation-transaction.py" "$work/before/$cpp" "$work/os/$cpp"
