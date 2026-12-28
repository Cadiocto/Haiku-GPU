#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86_64. This is a host regression harness. It does not open the GPU.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd)
root=${1:-$here/../snapshot}
if [[ $# -eq 0 && ! -d $root ]]; then root=$here/../../../..; fi
cd "$root"
base=experiments/run002
test -s "$base/FrameRing.cpp"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined
     -fno-sanitize-recover=all -Itests/run002-mock -I"$base")
for name in large_blt frame_dma frame_ring; do
    extra=()
    if [[ $name == frame_ring ]]; then extra+=("$base/FrameRing.cpp"); fi
    "${cxx[@]}" "tests/run002_$name.cpp" "${extra[@]}" -o "$tmp/$name"
    "$tmp/$name"
    echo "PASS host $name"
done
if [[ ${2:-} == --quick ]]; then exit 0; fi
for check in tests/run002-tl17/current-vtd.sh tests/run002-m2-desktop/check.sh \
    "$base/integration/check-desktop-routes.sh" tests/run002-rcs-window/check.sh; do
    bash "$check" >"$tmp/out" 2>&1 || { tail -30 "$tmp/out" >&2; exit 1; }
    echo "PASS host $check"
    if [[ $check == tests/run002-m2-desktop/check.sh ]]; then
        grep '^SCROLL ' "$tmp/out" | cut -d' ' -f1-11
    fi
done
echo 'PASS host regressions. Physical GPU, presentation and VCS are untested.'
