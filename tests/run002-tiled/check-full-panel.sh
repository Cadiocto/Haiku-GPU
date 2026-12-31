#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
old=$(realpath -e "${1:?pass N150ScreenDamage.cpp from 0f43afb}")
test "$(sha256sum <"$old" | cut -d' ' -f1)" = 566188ee1237773b6218d8ad4562fd65d9e4237eec8c728bde82cf9b76e9d3a4
d=experiments/run002/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
build=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$d" -Iexperiments/run002/render)
"${build[@]}" -Dn150_render=before -c "$old" -o "$tmp/old.o"
"${build[@]}" -Dn150_render=before -c "$d/N150TiledRenderer.cpp" -o "$tmp/tiles.o"
"${build[@]}" tests/run002-tiled/full-panel.cpp "$d"/{N150TiledRenderer,N150ScreenDamage}.cpp "$tmp/old.o" "$tmp/tiles.o" -o "$tmp/test"
"$tmp/test"
