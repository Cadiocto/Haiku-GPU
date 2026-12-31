#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Software EGL only. Optional reference headers reproduce the old defects.
set -euo pipefail
cd "$(dirname "$0")/../.."
export LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
if [[ -n ${KHRONOS_HEADERS:-} ]]; then flags+=(-isystem "$KHRONOS_HEADERS"); fi
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie -fsanitize="$SANITIZE"); fi
variants=(after)
if [[ $# == 1 ]]; then variants=(before after); fi
for variant in "${variants[@]}"; do
    src=experiments/run002/rcs
    if [[ $variant == before ]]; then src=$1; fi
    "${CXX:-g++}" "${flags[@]}" -I"$src" tests/run002-iris/exchange-reader-lifecycle.cpp -ldl -o "$w/$variant"
done
for driver in llvmpipe softpipe; do
    for variant in "${variants[@]}"; do
        for mode in normal foreign-unit rebind unbind resize format; do
            rc=0
            GALLIUM_DRIVER=$driver timeout 30 "$w/$variant" "$mode" >"$w/answer" || rc=$?
            expected=0
            outcome=REFUSED
            checked=1
            if [[ $mode == normal || $mode == foreign-unit ]]; then outcome=PASS; checked=16; fi
            if [[ $variant == before && $mode != normal ]]; then
                expected=3; outcome=OLD_DEFECT
                if [[ $mode == foreign-unit ]]; then checked=0; fi
            fi
            test "$rc" = "$expected"
            grep -Fx "EXCHANGE_READER mode=$mode outcome=$outcome checked=$checked GPU=NOT_RUN" "$w/answer"
            echo "$driver $variant $mode rc=$rc"
        done
    done
done
