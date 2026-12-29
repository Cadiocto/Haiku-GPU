#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
d=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$d/../.." && pwd)
app="$root/experiments/run002/app_server"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 -B "$d/../run002-tl18-desktop/stage.py" "${1:?RenkuOS pin or reference/host/os-parts}" "$work"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
    -O2 -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -no-pie \
    -I"$work" -I"$d/../run002-mock" -I"$d/../run002-tiled" -I"$d/../run002-tl18-desktop" \
    -I"$app" -I"$app/../render" "$d/front.cpp" "$app"/{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -o "$work/front"
"$work/front" | tee "$work/front.log"
python3 -B "$d/check.py" "$work/front.log"
