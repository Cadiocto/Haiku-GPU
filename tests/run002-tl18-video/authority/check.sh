#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Private host build, no installation. A CPU fixture supplies the pixels.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
tests=$root/tests
d=$root/experiments/run002
sdk=$(realpath -e "${1:?FFmpeg n6.1.5 private build prefix}/build")
va=$(realpath -e "${2:?libva 2.22 staged directory}")
grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
grep -Fxq '#define CONFIG_H264_VAAPI_HWACCEL 1' "$sdk/config_components.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
ulimit -c 0
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
       -g -O1 -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all
       -fno-omit-frame-pointer -DN150_DESKTOP_MEDIA_FILE
       -I"$d" -I"$d/kernel" -I"$d/render" -I"$d/media" -I"$d/hevc")
kernel=("${flags[@]}" -DN150_DESKTOP_SESSION -DN150_DESKTOP_VCS
        -I"$tests/run002-vcs-owner" -I"$tests/run002-mock" -I"$d/boot" -I"$d/owner"
        -I"$tests/run002-buffer-lab" -I"$tests/run002-tiled"
        -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1)
user=("${flags[@]}" -isystem "$va" -isystem "$sdk" -I"$d/media/libva")
# Keep the loader in the loop. Rename only the host's ioctl transport.
cc -shared -fPIC -O2 -DHAVE_SECURE_GETENV -Dioctl=n150MediaCall \
    -DSYSCONFDIR="\"$work\"" -DVA_DRIVERS_PATH="\"$work\"" \
    -I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
    -Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -ldl -o libva.so.2
g++ "${user[@]}" -Dioctl=n150MediaCall -shared -fPIC "$d/media/libva/renku_iHD.cpp" -o renku_iHD_drv_video.so
g++ "${kernel[@]}" -c "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache,NativeRenderDriver}.cpp "$here/model.cpp"
# Reuse checkLowDelay from the older unit test. Discard its synthetic
# VADisplay construction, main and ioctl wrapper at link time.
g++ "${user[@]}" -ffunction-sections -fdata-sections \
    -c "$tests/run002_avc_ip.cpp" -o validators.o
objcopy --localize-symbol=main validators.o
libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a)
if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
    if [[ -f "$sdk/../libdav1d.so" ]]; then
        libs+=("$sdk/../libdav1d.so")
    else
        read -r -a davlibs <<<"$(pkg-config --libs dav1d)"
        libs+=("${davlibs[@]}")
    fi
fi
g++ "${user[@]}" -no-pie "$here/avc.cpp" ./*.o \
    -Wl,--export-dynamic-symbol=n150MediaCall,--wrap=avpriv_open,--gc-sections \
    "${libs[@]}" ./libva.so.2 -Wl,-rpath,"$work" -lm -pthread -ldl -o avc
for geometry in 128x80 1920x1080; do
    ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
        -i "testsrc2=size=$geometry:rate=30,fade=in:n=21" -frames:v 22 -c:v libx264 -profile:v high \
        -x264-params 'ref=1:weightp=2:bframes=0:slices=2:cabac=1:keyint=19:scenecut=0' \
        -threads 1 -pix_fmt yuv420p -fflags +bitexact ip.mkv
    # Compare visible bytes against a tight independent decode. Distinct,
    # non-neutral padding in the model catches UV-base mistakes at 1080p.
    decode=(ffmpeg -nostdin -loglevel error -xerror -y -filter_threads 1 -threads 1 -i ip.mkv
            -threads 1 -pix_fmt nv12 -f rawvideo)
    "${decode[@]}" visible.nv12
    "${decode[@]}" -vf 'pad=iw:ceil(ih/16)*16:0:0:color=magenta' ip.nv12
    LD_LIBRARY_PATH="$work" LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$work/invalid" ./avc
done
