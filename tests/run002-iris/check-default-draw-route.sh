#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Software EGL only. With an optional old checkout, reproduce stale color.
set -euo pipefail
cd "$(dirname "$0")/../.."
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
if [[ -n ${KHRONOS_HEADERS:-} ]]; then flags+=(-isystem "$KHRONOS_HEADERS"); fi
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie -fsanitize="$SANITIZE"); fi
variants=(after)
if [[ $# == 1 ]]; then variants=(before after); fi
for variant in "${variants[@]}"; do
    src=.
    if [[ $variant == before ]]; then src=$1; fi
    "${CXX:-g++}" "${flags[@]}" \
        -I"$src/experiments/run002/rcs" -I"$src/experiments/run002/research/tl17-window/present" \
        tests/run002-iris/default-draw-route.cpp -ldl -o "$w/$variant"
    for mode in normal none; do
        rc=0
        timeout 40 "$w/$variant" "$mode" >"$w/answer" || rc=$?
        expected=0
        checked=16
        refused=0
        stale=0
        fault=0
        if [[ $mode == none ]]; then
            fault=1
            if [[ $variant == before ]]; then expected=3; checked=0; stale=16
            else refused=16; fi
        fi
        test "$rc" = "$expected"
        grep -Fx "DEFAULT_DRAW_ROUTE fault=$fault checked=$checked refused=$refused stale_accepted=$stale GPU=NOT_RUN" "$w/answer"
        echo "llvmpipe $variant $mode rc=$rc"
    done
done
