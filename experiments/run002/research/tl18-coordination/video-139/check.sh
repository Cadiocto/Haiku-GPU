#!/bin/bash
# SPDX-License-Identifier: MIT
# Host model only. No target execution and no access to a GPU.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:quarantine_size_mb=32}
here=$(cd "$(dirname "$0")" && pwd)
d=$(cd "$here/../../.." && pwd)
private=$(realpath -e "${1:?private FFmpeg 6.1.5 build prefix}")
va=$(realpath -e "${2:?staged libva 2.22}")
gl=$(realpath -e "${3:?Khronos include prefix}")
sdk=$private/build
grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
ulimit -c 0
python3 -B "$here/prepare.py" clips
(cd clips && sha256sum --quiet -c SHA256SUMS)
sed -n '/^\/\/ N150_STREAM_BEGIN$/,/^\/\/ N150_STREAM_END$/p' "$d/integration/NativeDirectWorker.cpp" \
    | sed 's@/boot/system/data/n150-test/@./clips/@' >verify.inc
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2 -g
       -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
       -I. -I"$d/media" -I"$d/render" -I"$d/app_server" -I"$d/rcs" -I"$d/media/libva"
       -isystem "$sdk" -isystem "$va" -isystem "$gl")
cc -shared -fPIC -O2 -DHAVE_SECURE_GETENV -Dioctl=n150ModelCall \
    -DSYSCONFDIR="\"$tmp\"" -DVA_DRIVERS_PATH="\"$tmp\"" \
    -I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c} "$d/media/libva/va_renku.c" \
    -Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -ldl -o libva.so.2
g++ "${flags[@]}" -Dioctl=n150ModelCall -shared -fPIC "$d/media/libva/renku_iHD.cpp" -o renku_iHD_drv_video.so
libs=("$sdk"/{libavcodec/libavcodec,libavutil/libavutil}.a)
if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
    if [[ -f $private/libdav1d.a ]]; then
        libs+=("$private/libdav1d.a")
    else
        libs+=("$private/libdav1d.so")
    fi
fi
g++ "${flags[@]}" -no-pie "$here/model.cpp" \
    -Wl,--export-dynamic-symbol=n150ModelCall,--wrap=avpriv_open \
    "${libs[@]}" ./libva.so.2 -Wl,-rpath,"$tmp" -lm -pthread -ldl -o worker
export LD_LIBRARY_PATH="$tmp" LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$tmp/invalid"
python3 -B "$here/check.py" "$sdk/config_components.h"
