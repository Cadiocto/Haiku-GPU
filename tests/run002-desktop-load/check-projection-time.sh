#!/bin/bash
# SPDX-License-Identifier: MIT
# Optional argument is a clean checkout at the control point 8ecfb613.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
s=$r/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^status_t transferRegions(/,/^}/p' "$r/kernel/NativeRenderService.cpp" >"$tmp/transfer.inc"
build() {
    "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror -DPAIR_CLOCK \
        -I"$s" -I"$r/render" -I"$r" -I"$tmp" -Itests/run002-mock -Itests/run002-buffer-lab \
        "$d/projection-time.cpp" "$d/service.cpp" "$1" \
        "$s/"{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$tmp/$2"
}
run() {
    echo "client=$1"
    "$tmp/$1"
}
build "$s/N150FrameClient.cpp" candidate
if [[ $# == 1 ]]; then
    cp "$1/$s/N150FrameClient.cpp" "$tmp/baseline.cpp"
    echo "677f87bcf3248d866a6c3af1188086de502635558010f63c47edfea63013251b  $tmp/baseline.cpp" | sha256sum --quiet -c -
    build "$tmp/baseline.cpp" baseline
    run baseline
    run candidate
    run candidate
    run baseline
else
    run candidate
fi
