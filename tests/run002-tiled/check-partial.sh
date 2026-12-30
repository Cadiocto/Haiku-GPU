#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Paired Linux RAM benchmark. Argument is the parent N150ScreenDamage.cpp.
set -euo pipefail
old=$(realpath -e "${1:?pass N150ScreenDamage.cpp from 4f6f2b16, or e36a0f1b with --short or --edges, or f88bcffc with --narrow}")
shift
if [[ $# == 0 ]]; then
    expected=3216e8c2253f1a81e61516c64655743963256c9215b1d0d3389d09a9839cfe1f
elif [[ $# == 1 && ( $1 == --short || $1 == --edges ) ]]; then
    expected=2788f72ba93196c481eb250c1769938b8d5e97773eae7b32a6f41c4e6e365c70
elif [[ $# == 1 && $1 == --narrow ]]; then
    expected=b4cb5af6d833d82c01045f1efc4595bd926e70f053d97a4599a82cda83aba3cb
else
    exit 2
fi
cd "$(dirname "$0")/../.."
test "$(sha256sum <"$old" | cut -d' ' -f1)" = "$expected"
d=experiments/run002/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
build=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$d" -Iexperiments/run002/render)
"${build[@]}" -Dn150_render=before -c "$old" -o "$tmp/old.o"
"${build[@]}" -Dn150_render=before -c "$d/N150TiledRenderer.cpp" -o "$tmp/tiles.o"
"${build[@]}" tests/run002-tiled/partial.cpp "$d"/{N150TiledRenderer,N150ScreenDamage}.cpp \
  "$tmp/old.o" "$tmp/tiles.o" -o "$tmp/partial"
"$tmp/partial" "$@"
