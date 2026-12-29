#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
tests=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$tests/../../experiments/run002/media" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I"$tests/.." -idirafter "$tests/../run002-mock" -I"$here/../app_server" -I"$here/../rcs"
    -isystem "$host/ff-sdk" -isystem "$host/libva" -isystem "$host/khronos"
    -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_GL_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -no-pie "$tests/video.cpp" \
    "$here/../app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create ./renku_iHD_drv_video.so \
    -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 \
    -ldl -o video
if readelf -d video | grep -E '\[lib(EGL|GL|GLX|OpenGL)\.'; then
    echo "Unexpected system GL dependency" >&2
    exit 1
fi
run002_consume_clip() {
    ./video clip.mkv "$codec" "$bits" textures
    ./video clip.mkv "$codec" "$bits" images
    ./video clip.mkv "$codec" "$bits" cached
}
source "$here/generate-clips.sh"
