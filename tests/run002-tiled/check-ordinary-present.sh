#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Paired normal production presentCompleted() route, host RAM only.
set -euo pipefail
cd "$(dirname "$0")/../.."
old=$(realpath -e "${1:?pass N150ScreenDamage.cpp from 6cdd008b2d1a}")
test "$(sha256sum <"$old" | cut -d' ' -f1)" = a3bc170c715458e06b74cc0b920081abeef778845adf090a31bfc9182ae20871
d=experiments/run002/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
build=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$d" -Iexperiments/run002/render)
"${build[@]}" -Dn150_render=before -c "$old" -o "$tmp/old.o"
"${build[@]}" -Dn150_render=before -c "$d/N150TiledRenderer.cpp" -o "$tmp/tiles.o"
"${build[@]}" tests/run002-tiled/ordinary-present.cpp "$d"/{N150TiledRenderer,N150ScreenDamage}.cpp "$tmp/old.o" "$tmp/tiles.o" -o "$tmp/test"
"$tmp/test"
