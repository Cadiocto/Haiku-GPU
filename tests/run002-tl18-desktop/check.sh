#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tests/run002-tl18-desktop
base=experiments/run002
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 -B "$d/stage.py" "$1" "$work"
flags=()
if [[ ${SCROLL:-0} == 1 ]]; then flags+=(-DN150_OVERLAP_SCROLL=1); fi
g++ "${flags[@]}" -std=c++17 -Wall -Wextra -Werror -O2 -I"$work" -Itests/run002-mock \
    -Itests/run002-tiled -I"$d" -I"$base/app_server" -I"$base/render" \
    "$d/SessionScene.cpp" "$d/model.cpp" "$base/app_server/"{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
"$work/model"
python3 -B "$base/app_server/verify-desktop-session.py" "$work/model" --wrapped-model
# This negative control has no compositor. Reach the real ioctl
# check even when called from the full TL18 desktop environment.
if TL18_PROFILE=0 python3 -B "$base/app_server/verify-desktop-session.py" "$work/model" >"$work/refuse" 2>&1; then
    echo "accepted model as native" >&2
    exit 1
fi
grep -Fq 'frame ioctl call' "$work/refuse"
echo "TL18 native verifier rejects the wrapped model"
