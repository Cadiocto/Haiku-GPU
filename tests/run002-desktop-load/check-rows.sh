#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
s=$r/app_server
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -I"$s" -I"$r/render" -I"$r"
    -Itests/run002-mock -Itests/run002-buffer-lab -no-pie)
if [[ ${SCALAR:-0} == 1 ]]; then flags+=(-U__SSE2__); fi
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all); fi
"${CXX:-g++}" "${flags[@]}" "$d/row-replay.cpp" \
    "$s"/{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/replay"
"$work/replay" "${SEED:-150018}" "${SESSIONS:-21}"
