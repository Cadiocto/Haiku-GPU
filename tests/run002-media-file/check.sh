#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
tests=$root/tests
d=$root/experiments/run002
host=$(realpath -e "${1:?TL18 kit/reference/host}")
intel=$(realpath -e "${2:?Intel media-driver 24.4.4 vdbox}")
sdk=$host/ff-sdk
va=$host/libva
if [[ ${3:-} == --private-ffmpeg6 ]]; then
    private=$(realpath -e "${4:?private FFmpeg build}")
    va=$(realpath -e "${5:?staged libva 2.22}")
    sdk=$private/build
elif [[ -n ${3:-} ]]; then
    echo "Expected --private-ffmpeg6, received $3" >&2
    exit 2
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti)
kernel=("${flags[@]}" -I"$tests/run002-vcs-owner" -I"$tests/run002-mock"
 -I"$d" -DN150_DESKTOP_SESSION -I"$d/boot" -I"$d/owner" -I"$d/kernel" -I"$d/render"
 -I"$d/media" -I"$d/hevc" -I"$tests/run002-buffer-lab" -I"$tests/run002-tiled"
 -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1 -DN150_DESKTOP_VCS -DN150_DESKTOP_MEDIA_FILE)
stack=("${kernel[@]}" -ffreestanding -mno-red-zone -O2 -Wframe-larger-than=768
 -include "$tests/run002-media-file/heap.h")
g++ "${stack[@]}" -c "$d/kernel/NativeRenderDriver.cpp" -o driver.o
g++ "${stack[@]}" -x c++ -c -o provider.o - <<'CPP'
#include "NativeMediaDesktop.h"
using namespace n150_media;
MediaFileProvider owner(NativeMediaDesktop::Policy& p) { return NativeMediaDesktop::provider(p); }
CPP
nm -u provider.o >provider.symbols
if grep -F 'user_memcpy' provider.symbols; then
    echo 'Unexpected user pointer in private provider' >&2
    exit 1
fi
nm -u driver.o >driver.symbols
if grep -E 'NativeVcs|NativeHevc|gN150VideoEngine|gN150RenderService' driver.symbols; then
    echo 'Unexpected direct dependency across render/service boundary' >&2
    exit 1
fi
echo 'PASS freestanding render driver and private provider stack bound'
san=(-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
g++ "${kernel[@]}" "${san[@]}" -c "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache,NativeRenderDriver}.cpp
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
if [[ ${3:-} == --private-ffmpeg6 ]]; then
    grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
    libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
          "$private/libva.so.2" -Wl,-rpath,"$private")
    if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
        if [[ -f "$private/libdav1d.so" ]]; then
            libs+=("$private/libdav1d.so")
        else
            dav_flags=$(pkg-config --libs dav1d)
            read -r -a dav_libs <<<"$dav_flags"
            libs+=("${dav_libs[@]}")
        fi
    fi
fi
flags+=(-isystem "$va" -isystem "$sdk" -I"$d/media" -I"$d/media/libva"
    -I"$d" -I"$d/kernel" -I"$d/render" -I"$d/hevc" -I. "${san[@]}")
g++ "${flags[@]}" -fPIC -shared "$d/media/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
link=(NativeVtdImage.o NativeVcsEngine.o NativeCache.o NativeRenderDriver.o
      -Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so "${libs[@]}" -lm -pthread -ldl)
g++ "${kernel[@]}" "${san[@]}" -DN150_VCS_IP_TEST -c "$tests/run002-vcs-owner/main.cpp" -o ip-model.o
g++ "${flags[@]}" -DN150_DESKTOP_MEDIA_FILE -no-pie "$tests/run002_avc_ip.cpp" ip-model.o "${link[@]}" -o ip
for geometry in 128x80 1920x1088; do
    ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
        -i "testsrc2=size=$geometry:rate=30,fade=in:n=21" -frames:v 22 -c:v libx264 -profile:v high \
        -x264-params 'ref=1:weightp=2:bframes=0:slices=2:cabac=1:keyint=19:scenecut=0' \
        -threads 1 -pix_fmt yuv420p -fflags +bitexact ip.mkv
    ffmpeg -nostdin -loglevel error -y -threads 1 -filter_threads 1 -i ip.mkv \
        -threads 1 -pix_fmt nv12 -f rawvideo ip.nv12
    ./ip ip.mkv
done
base=mhw_vdbox_hcp_hwcmd_g12_X
impl=mhw_vdbox_hcp_g12_X.cpp
[[ $(git hash-object "$intel/$base.h") == 14d17d0269d7cd493b1591aa2130302d3a219361 ]]
[[ $(git hash-object "$intel/$base.cpp") == 00c2f93e56c077f2fde4e30b3fd57a93276d12b6 ]]
[[ $(git hash-object "$intel/$impl") == 2028af5db06073a71a404eca05d75a0bc21012d9 ]]
sed -n '985,1003p;1006,1155p;1173,1181p' "$intel/$impl" >size-method.inc
python3 -B "$tests/run002-hevc/control.py" "$host/mesa/src/intel/genxml" >control.inc
cp "$tests/run002-mock/KernelExport.h" "$tests/run002-buffer-lab/Drivers.h" "$tests/run002-tiled/module.h" .
g++ "${kernel[@]}" "${san[@]}" -DN150_VCS_HCP_TEST -c "$tests/run002-vcs-owner/main.cpp" -o hcp-model.o
g++ "${flags[@]}" -DN150_VCS_HCP_TEST -isystem "$intel" -no-pie \
    "$tests/run002-hevc/main.cpp" "$intel/$base.cpp" hcp-model.o "${link[@]}" -o capture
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
            -threads 1 -pix_fmt "$output" -f rawvideo pipe:1 | ./capture clip.mkv "$bits" 8
        if [[ $geometry == 128x80 && $bits == 8 ]]; then
            ffmpeg -nostdin -loglevel error -xerror -threads 1 -filter_threads 1 -i clip.mkv \
                -threads 1 -pix_fmt "$output" -f rawvideo fault.raw
            for trial in claim enter drift revoke copyin copyout give drain; do
                N150_MEDIA_FILE_FAULT=$trial ./capture clip.mkv "$bits" 8 <fault.raw >fault.log
                case "$trial" in
                    claim|enter|drift|copyin) expected=0 ;;
                    revoke|copyout) expected=1 ;;
                    give|drain) expected=8 ;;
                esac
                grep -Fx "PASS render ioctl fault=$trial loaded=$expected VCS=NOT_RUN" fault.log
            done
        fi
    done
done
