#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Optional argument is a clean checkout containing the pinned old client.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
sed -n '/^status_t transferRegions(/,/^}/p' "$r/kernel/NativeRenderService.cpp" > "$w/transfer.inc"
build() {
    local client=$1
    shift
    "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -I"$client" -I"$r/app_server" \
        -I"$r/render" -I"$r" -I"$w" -Itests/run002-mock -Itests/run002-buffer-lab \
        "$d/repeats.cpp" "$d/service.cpp" "$client/N150FrameClient.cpp" \
        "$r/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$w/model"
    "$w/model" "$@"
}
if [[ $# == 1 ]]; then
    old="$1/$r/app_server"
    (cd "$old" && sha256sum --quiet -c - <<'HASH'
83562978d614397805a981dc1c7afb4ae2108daa9ccf5adc3c2472fd2198127b  N150FrameClient.h
aba479140aa743b1c06283a95a7ae7e9f4148f3599cdb8c082a72e4f935926b4  N150FrameClient.cpp
HASH
    )
    build "$old" --baseline
fi
build "$r/app_server"
