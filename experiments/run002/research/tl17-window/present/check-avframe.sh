#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
base=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$base/../../../media" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sdk=$(realpath -e "${1:?FFmpeg 7.1.6 headers}")
cd "$tmp"
flags=()
if [[ ${N150_AV_ASAN:-0} == 1 ]]; then
    flags+=(-fsanitize=address -fno-omit-frame-pointer -no-pie)
fi
"${CXX:-g++}" "${flags[@]}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -DN150_AVFRAME -isystem "$sdk" "$base/scene.cpp" \
    -l:libEGL.so.1 -l:libGL.so.1 -l:libX11.so.6 -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -o test
run002_consume_clip() { cp clip.mkv "$codec$bits.mkv"; }
source "$here/generate-clips.sh"
if [[ ${2:-} == --window ]]; then
    xvfb-run -a -s '-screen 0 1200x1920x24 -nolisten tcp' ./test --window
else
    ./test
fi
