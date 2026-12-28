#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all "$here/scene.cpp" -l:libEGL.so.1 -l:libGL.so.1 -l:libX11.so.6 -o "$tmp/composite"
ffmpeg -v error -nostdin -filter_threads 1 -f lavfi -i "testsrc2=size=1920x1080:rate=30" \
    -frames:v 4 -c:v libx264 -preset ultrafast -threads 2 -pix_fmt yuv420p -colorspace bt709 \
    -color_range tv "$tmp/input.mkv"
ffmpeg -v error -nostdin -threads 2 -hwaccel none -filter_threads 1 -i "$tmp/input.mkv" \
    -pix_fmt nv12 -f rawvideo "$tmp/movie.nv12"
export DESKVIDEO_NV12="$tmp/movie.nv12"
unset DESKVIDEO_CROP
"$tmp/composite"
DESKVIDEO_CROP=1 "$tmp/composite"
rc=0
"$tmp/composite" --require-iris || rc=$?
test "$rc" = 77
echo 'PASS software rejected as Iris'
if [[ ${1:-} == --window ]]; then
    xvfb-run -a -s '-screen 0 1200x1920x24 -nolisten tcp' "$tmp/composite" --window
    DESKVIDEO_CROP=1 xvfb-run -a -s '-screen 0 1200x1920x24 -nolisten tcp' "$tmp/composite" --window
fi
