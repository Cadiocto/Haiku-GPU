#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
m=$(cd "$here/../../../experiments/run002/media" && pwd)
va=$(realpath -e "${1:?pass staged libva 2.22.0}")
sdk=$(realpath -e "${2:?pass patched FFmpeg n6.1.5 build root}")
lib=$(realpath -e "${3:?pass host libva.so.2 directory}")
grep -Fx '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
grep -Fx '#define CONFIG_AV1_VAAPI_HWACCEL 1' "$sdk/config_components.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags=(-no-pie -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all
       -fno-omit-frame-pointer)
"${CC:-cc}" -std=c11 "${flags[@]}" -isystem "$sdk" -isystem "$va" "$here/ffmpeg.c" \
    "$sdk"/{libavcodec/libavcodec,libavutil/libavutil}.a \
    -Wl,--wrap=vaCreateBuffer,--wrap=vaDestroyBuffer,--wrap=av_realloc_array \
    "$lib/libva.so.2" -Wl,-rpath,"$lib" -lm -pthread -ldl -o ffmpeg-callbacks
./ffmpeg-callbacks "${@:4}"
"${CXX:-g++}" -std=c++17 -isystem "$va" "${flags[@]}" -I"$m/libva" -I"$m/../render" \
    "$here/layout.cpp" -o layout
./layout
