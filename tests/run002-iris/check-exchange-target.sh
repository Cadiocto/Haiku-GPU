#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Software EGL only. Optional reference headers reproduce the old false receipt.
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
    "${CXX:-g++}" "${flags[@]}" -I"$src" tests/run002-iris/exchange-target.cpp -ldl -o "$w/$variant"
done
for driver in llvmpipe softpipe; do
    for variant in "${variants[@]}"; do
        modes=(normal rebind detach-before detach-after replace)
        # Optional historical reference headers predate the FBO guard. Keep
        # their previous five cases; run the new storage/route cases on the
        # production variant, including genuine timeout and restored binding.
        if [[ $variant == after ]]; then
            modes+=(timeout foreign-binding resize-before resize-after format-after draw-none
                width-only height-only read-resize)
        fi
        for mode in "${modes[@]}"; do
            rc=0
            GALLIUM_DRIVER=$driver timeout 30 "$w/$variant" "$mode" >"$w/answer" || rc=$?
            expected=0
            outcome=REFUSED
            if [[ $mode == normal || $mode == timeout || $mode == foreign-binding ]]; then outcome=PASS
            elif [[ $variant == before ]]; then expected=3; outcome=STALE_ACCEPTED; fi
            test "$rc" = "$expected"
            grep -Fx "EXCHANGE_TARGET mode=$mode outcome=$outcome GPU=NOT_RUN" "$w/answer"
            echo "$driver $variant $mode rc=$rc"
        done
    done
done
