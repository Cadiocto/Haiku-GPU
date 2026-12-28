#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from the project root. DesktopQueue is intentionally left CPU-only.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
drawing=$base/app_server
sha256sum --quiet -c "$here/INPUTS.sha256"
for mode in default scalar; do
    flags=()
    if [[ $mode == scalar ]]; then flags=(-U__SSE2__); fi
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -g -fsanitize=undefined \
        -fno-sanitize-recover=all "${flags[@]}" -I"$drawing" -I"$base/render" \
        "$here/sequence.cpp" "$drawing/"{N150TiledRenderer,N150ScreenDamage}.cpp -o "$tmp/sequence"
    printf '%s ' "$mode"
    "$tmp/sequence"
done
