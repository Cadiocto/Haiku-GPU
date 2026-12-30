#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:quarantine_size_mb=32}
tests=$(cd "$(dirname "$0")" && pwd)
d=$(cd "$tests/../../experiments/run002" && pwd)
private=$(realpath -e "${1:?private FFmpeg 6.1.5 build prefix}")
va=$(realpath -e "${2:?libva 2.22 prefix}")
sdk=$private/build
grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O1 -g
       -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
       -I"$tests/.." -I"$d/media" -I"$d/render" -I"$d/media/libva"
       -isystem "$sdk" -isystem "$va")
libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a)
if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
    libs+=(-L"$private" -ldav1d)
fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$d/media/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -no-pie "$tests/display-order.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
    ./renku_iHD_drv_video.so "${libs[@]}" "$private/libva.so.2" -Wl,-rpath,"$private" -lm -pthread -ldl -o display
for bits in 8 10; do
    for codec in av1 vp9 hevc; do
        python3 -B "$tests/display-order.py" "$codec" "$bits"
        ./display "$codec" "$bits"
    done
done
