#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Full-host only. No CP37-D staging and no device access.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -pthread -fsanitize=undefined
    -fno-sanitize-recover=all -Itests/run002-mock -Itests/run002-buffer-lab
    -Itests/run002-tiled -I"$base" -I"$base/render" -I"$base/kernel" -I"$base/app_server")
cxx=${CXX:-g++}
# Give render-v1 slot allocation its own OS fixture. The real CopyJob DMA
# allocator uses the existing run002_job-fixture.inc locked-area model.
"$cxx" "${flags[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
python3 -B tests/run002_app_server_adapter.py --emit-drawing "$work/drawing.inc"
"$cxx" "${flags[@]}" -I"$work" tests/run002-tiled/{renderer,drawing}.cpp "$work/driver.o" \
    "$base"/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp \
    "$base"/app_server/{N150RenderAdapter,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=malloc -o "$work/renderer"
"$work/renderer" --scroll
"$work/renderer" --rotated-scroll
"$work/renderer"
if "$cxx" -dM -E -x c++ /dev/null | grep '^#define __SSE2__ ' >/dev/null; then
    "$cxx" "${flags[@]}" tests/run002-tiled/front-order.cpp \
        "$base/app_server/N150TiledRenderer.cpp" -o "$work/front-order"
    "$work/front-order"
fi
for mode in default scalar; do
    options=()
    if [[ $mode == scalar ]]; then options+=(-U__SSE2__); fi
    for test in damage present edge-guard; do
        "$cxx" "${flags[@]}" "${options[@]}" "tests/run002-tiled/$test.cpp" \
            "$base"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/$test"
        "$work/$test"
    done
done
"$cxx" "${flags[@]}" tests/run002-tiled/transaction.cpp -o "$work/transaction"
"$work/transaction"
