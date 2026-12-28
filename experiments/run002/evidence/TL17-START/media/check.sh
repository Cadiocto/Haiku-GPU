#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
d=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
sha256sum --quiet -c "$d/INPUTS.sha256"
for mode in default scalar; do
    flags=()
    if [[ $mode == scalar ]]; then flags=(-U__SSE2__); fi
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
        -fno-sanitize-recover=all -I"$base" -I"$base/render" "${flags[@]}" \
        "$d/layers.cpp" "$base/rcs/RcsStage.cpp" \
        "$base/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp -o "$tmp/layers"
    printf '%s ' "$mode"
    "$tmp/layers"
done
