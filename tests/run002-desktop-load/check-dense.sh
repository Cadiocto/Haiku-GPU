#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Optional argument provides a checkout with the 960ffcd client.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
s=$r/app_server
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^status_t transferRegions(/,/^}/p' "$r/kernel/NativeRenderService.cpp" >"$tmp/transfer.inc"
flags=(-DWINDOW_TEST -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror -no-pie
    -I"$s" -I"$r/render" -I"$r" -Itests/run002-mock -Itests/run002-buffer-lab -I"$tmp")
if [[ ${SANITIZE:-} ]]; then
    flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
run() {
    local client=$1
    # Observe the client only. The wrapper and kernel transport must not
    # charge memcpy's from the host fixture to scratch preparation.
    "${CXX:-g++}" -I"$client" "${flags[@]}" -fno-builtin-memcpy -fno-builtin-memset \
        -c "$client/N150FrameClient.cpp" -o "$tmp/frame.o"
    objcopy --redefine-sym memcpy=dense_copy --redefine-sym memset=dense_set "$tmp/frame.o"
    "${CXX:-g++}" -I"$client" "${flags[@]}" "$d/dense-window.cpp" "$d/service.cpp" "$tmp/frame.o" \
        "$s/"{N150TiledRenderer,N150ScreenDamage}.cpp -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$tmp/model"
    "$tmp/model" "$2"
}
if [[ $# == 1 ]]; then
    (cd "$1/$s" && sha256sum --quiet -c - <<'HASH'
5000513deaece9bb86c3a77f4f3bf5e5ba168c9b22a12d12c5ee989e8e0f955d  N150FrameClient.h
65277d42380ad2aed097d4b5b1b06ec85d233f061623f64c3ac8b04587e8d57c  N150FrameClient.cpp
HASH
    )
    run "$1/$s" old
fi
run "$s" new
