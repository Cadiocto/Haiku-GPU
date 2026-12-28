#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
old=$(realpath -e "$1")
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
src=tests/run002-m2-desktop/compare-scroll.cpp
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -I"$base/render")
if [[ -n ${BD_SAN:-} ]]; then
    flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -no-pie)
fi
for label in before after; do
    app=$base/app_server
    if [[ $label == before ]]; then app=$old; fi
    for f in "$src" "$app"/{N150TiledRenderer,N150ScreenDamage}.cpp; do
        "${CXX:-g++}" "${flags[@]}" -I"$app" -Dn150_render="bd_$label" -DMEASURE="$label" \
            -c "$f" -o "$work/$label-$(basename "$f").o"
    done
done
"${CXX:-g++}" "${flags[@]}" "$src" "$work"/*.o -Wl,--wrap=open -o "$work/compare"
"$work/compare"
