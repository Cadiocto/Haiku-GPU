#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
tests=$root/tests
d=$root/experiments/run002
sdk=$(realpath -e "${1:?Private FFmpeg 6.1.5 directory}/build")
va=$(realpath -e "${2:?Staged libva 2.22}")
grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
grep -Fxq '#define CONFIG_HEVC_VAAPI_HWACCEL 1' "$sdk/config_components.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
    -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
kernel=("${flags[@]}" -I"$tests/run002-vcs-owner" -I"$tests/run002-mock"
 -I"$d" -DN150_DESKTOP_SESSION -I"$d/boot" -I"$d/owner" -I"$d/kernel" -I"$d/render"
 -I"$d/media" -I"$d/hevc" -I"$tests/run002-buffer-lab" -I"$tests/run002-tiled"
 -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1 -DN150_DESKTOP_VCS -DN150_DESKTOP_MEDIA_FILE)
g++ "${kernel[@]}" -c "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache,NativeRenderDriver}.cpp \
    "$tests/run002-hcp-file/model.cpp"
flags+=(-isystem "$va" -isystem "$sdk" -I"$d/media" -I"$d/media/libva"
    -I"$d" -I"$d/kernel" -I"$d/render" -I"$d/hevc")
cc -shared -fPIC -O2 -DHAVE_SECURE_GETENV \
    -DSYSCONFDIR="\"$work\"" -DVA_DRIVERS_PATH="\"$work\"" \
    -I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
    -Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -Wl,--wrap=ioctl -ldl -o libva.so.2
g++ "${flags[@]}" -fPIC -shared "$d/media/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a)
if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
    if [[ -f "$sdk/../libdav1d.so" ]]; then
        libs+=("$sdk/../libdav1d.so")
    else
        dav_flags=$(pkg-config --libs dav1d)
        read -r -a dav_libs <<<"$dav_flags"
        libs+=("${dav_libs[@]}")
    fi
fi
g++ "${flags[@]}" -no-pie "$tests/run002-hcp-file/player.cpp" ./*.o \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=avpriv_open,--wrap=malloc,--wrap=free "${libs[@]}" \
    ./libva.so.2 -Wl,-rpath,"$work" -lm -pthread -ldl -o player
export LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$work/invalid"
for bits in 8 10; do
    fmt=yuv420p
    output=nv12
    if [[ $bits == 10 ]]; then fmt=yuv420p10le; output=p010le; fi
    for geometry in 128x80 1920x1080 3840x2160; do
        params=log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:bframes=0:scenecut=0:open-gop=0:keyint=6
        ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
            -i "testsrc2=size=$geometry:rate=30" -frames:v 8 -c:v libx265 \
            -x265-params "$params" -threads 1 -pix_fmt "$fmt" -fflags +bitexact clip.mkv
        ffmpeg -nostdin -loglevel error -xerror -threads 1 -filter_threads 1 -i clip.mkv \
            -threads 1 -pix_fmt "$output" -f rawvideo pipe:1 | ./player clip.mkv "$bits" good 8
        # Keep the default CI pass short. The opt-in 60 s input exercises
        # 600 complete rotations of the three output surfaces per depth,
        # without storing a multi-gigabyte reference or using a GPU.
        if [[ ${N150_HCP_ENDURANCE:-0} == 1 && $geometry == 1920x1080 ]]; then
            ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
                -i "testsrc2=size=$geometry:rate=30" -frames:v 30 -c:v libx265 \
                -x265-params "$params" -threads 1 -pix_fmt "$fmt" -fflags +bitexact second.mkv
            ffmpeg -nostdin -loglevel error -y -xerror -stream_loop 59 -i second.mkv \
                -an -c:v copy -frames:v 1800 minute.mkv
            ffmpeg -nostdin -loglevel error -xerror -threads 1 -filter_threads 1 -i minute.mkv \
                -threads 1 -pix_fmt "$output" -f rawvideo pipe:1 | ./player minute.mkv "$bits" endurance 1800
        fi
        if [[ $geometry == 128x80 ]]; then
            ffmpeg -nostdin -loglevel error -y -xerror -threads 1 -filter_threads 1 -i clip.mkv \
                -threads 1 -pix_fmt "$output" -f rawvideo ref.raw
            ./player clip.mkv "$bits" both 8 <ref.raw
            for trial in ordinary empty profile revoke lost; do
                ./player clip.mkv "$bits" "$trial" 0 <ref.raw 2>fault.log
                if grep -F 'Failed to destroy' fault.log; then exit 1; fi
            done
            for trial in bframes=2 weightp=1; do
                ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
                    -i "testsrc2=size=$geometry:rate=30" -frames:v 8 -c:v libx265 \
                    -x265-params "$params:$trial" -threads 1 -pix_fmt "$fmt" -fflags +bitexact refused.mkv
                ./player refused.mkv "$bits" "$trial" 0 <ref.raw 2>fault.log
                if grep -F 'Failed to destroy' fault.log; then exit 1; fi
            done
        fi
    done
done
