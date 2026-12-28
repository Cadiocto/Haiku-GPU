#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
args=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined
    -fno-sanitize-recover=all -I"$base/rcs" -I"$here" -Itests/run002-buffer-lab
    -Itests/run002-mock -I"$base/render" -Dgeteuid=lab_test_euid
    "$base/rcs/RcsStage.cpp" "$base/render/BufferLabDriver.cpp")
python3 -B "$here/derive.py" "$base/rcs/egl-reference.cpp" "$work/window.cpp"
for kind in pbuffer window; do
    src="$base/rcs/egl-reference.cpp"
    if [[ $kind == window ]]; then src="$work/window.cpp"; fi
    "${CXX:-g++}" "${args[@]}" "$src" -l:libEGL.so.1 -l:libGL.so.1 -l:libX11.so.6 -o "$work/$kind"
done
"$work/pbuffer"
if [[ ${1:-} == --compile-window-only ]]; then
    echo 'Window compiled, X11 execution not requested'
    exit
fi
xvfb-run -a -s '-screen 0 1280x800x24 -nolisten tcp' "$work/window"
bash "$here/../../rcs/test-gl-exchange.sh" --window
bash "$here/present/check.sh" --window
