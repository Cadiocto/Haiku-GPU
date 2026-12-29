#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Optional end-to-end test. Nothing is installed or loaded on the target.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
d=$root/experiments/run002
sdk=$(realpath -e "${1:?Private FFmpeg 6.1.5 directory}/build")
va=$(realpath -e "${2:?Staged libva 2.22}")
grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
grep -Fxq '#define CONFIG_PIC 1' "$sdk/config.h"
for name in H264 HEVC; do
    grep -Fxq "#define CONFIG_${name}_VAAPI_HWACCEL 1" "$sdk/config_components.h"
done
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
    -fPIC -shared -g -O1 -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all
    -isystem "$va" -isystem "$sdk" -I"$d/media" -I"$d/media/libva"
    -I"$d" -I"$d/kernel" -I"$d/render" -I"$d/hevc")
cc -shared -fPIC -O2 -DHAVE_SECURE_GETENV -Dioctl=n150MediaCall \
    -DSYSCONFDIR="\"$work\"" -DVA_DRIVERS_PATH="\"$work\"" \
    -I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
    -Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -ldl -o libva.so.2
g++ "${flags[@]}" -Dioctl=n150MediaCall "$d/media/libva/renku_iHD.cpp" -o renku_iHD_drv_video.so
libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a)
if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
    if [[ -f "$sdk/../libdav1d.so" ]]; then
        libs+=("$sdk/../libdav1d.so")
    else
        read -r -a dav_libs <<<"$(pkg-config --libs dav1d)"
        libs+=("${dav_libs[@]}")
    fi
fi
g++ "${flags[@]}" "$root/tests/run002-tl18/media-ffmpeg.cpp" -Wl,--exclude-libs,ALL,--wrap=avpriv_open \
    "${libs[@]}" ./libva.so.2 -Wl,-rpath,"$work" -lm -pthread -ldl -o libmediafixture.so
common=(-nostdin -loglevel error -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate=30 -frames:v 2)
ffmpeg "${common[@]}" -c:v libx264 -profile:v high \
    -x264-params 'ref=1:weightp=2:bframes=0:slices=2:cabac=1:keyint=19:scenecut=0' \
    -threads 1 -pix_fmt yuv420p -fflags +bitexact ip.mkv
for name in main main10; do
    fmt=yuv420p
    if [[ $name == main10 ]]; then fmt=yuv420p10le; fi
    ffmpeg "${common[@]}" -c:v libx265 -threads 1 -pix_fmt "$fmt" -fflags +bitexact \
        -x265-params 'log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:bframes=0:scenecut=0:open-gop=0:keyint=6' "$name.mkv"
done
export LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$work/invalid"
if ! N150_TEST_MEDIA_DSO="$work" N150_TEST_MEDIA=1 N150_TEST_ENGINES=1 N150_TEST_IRIS=empty \
    bash "$root/tests/run002-tl18/check.sh" --desktop 2>"$work/errors.log"; then
    cat "$work/errors.log" >&2
    exit 1
fi
if grep -F 'Failed to destroy' "$work/errors.log"; then exit 1; fi
