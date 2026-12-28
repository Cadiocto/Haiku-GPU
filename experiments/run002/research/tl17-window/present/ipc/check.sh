#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
base=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$base/../../../../media" && pwd)
sdk=$(realpath -e "${1:?FFmpeg 7.1.6 headers}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
flags=()
if [[ ${N150_IPC_ASAN:-0} == 1 ]]; then
    flags+=(-fsanitize=address -fno-omit-frame-pointer -no-pie)
fi
"${CXX:-g++}" "${flags[@]}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -isystem "$sdk" "$base/main.cpp" \
    -l:libEGL.so.1 -l:libGL.so.1 -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -o test
run002_consume_clip() {
    cp clip.mkv "$codec$bits.mkv"
    local packing=nv12
    if [[ $bits == 10 ]]; then packing=p010le; fi
    ffmpeg -y -v error -xerror -nostdin -threads 1 -filter_threads 1 -hwaccel none -i clip.mkv \
        -map 0:v:0 -fps_mode passthrough -threads 1 -pix_fmt "$packing" -f rawvideo "$codec$bits.raw"
}
source "$here/generate-clips.sh"
timeout --kill-after=5 180 ./test
