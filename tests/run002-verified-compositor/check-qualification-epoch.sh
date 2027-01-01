#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
app=$repo/experiments/run002/app_server
render=$repo/experiments/run002/render
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
touch "$work/"{fs_info.h,image.h}
printf '#include "ports-kit.h"\nconstexpr int B_OK=0;\ninline int64_t system_time() { return porttest::tick; }\n' >"$work/OS.h"
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -DN150_DESKTOP_QUALIFY=1
    -I"$work" -I"$here/../run002-tl18-desktop" -I"$app" -I"$render" -no-pie)
if [[ ${SANITIZE:-} ]]; then
    flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
"${CXX:-g++}" "${flags[@]}" "$here/qualification-epoch.cpp" "$app/"{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/check"
"$work/check"
"${CXX:-g++}" "${flags[@]}" "$here/panel-command.cpp" -o "$work/command"
"$work/command"
