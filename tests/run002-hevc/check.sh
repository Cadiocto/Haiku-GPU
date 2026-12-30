#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
testdir=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$testdir/../../experiments/run002/media" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=mhw_vdbox_hcp_hwcmd_g12_X
impl=mhw_vdbox_hcp_g12_X.cpp
if [[ ${2:-} == --fetch ]]; then
    intel=$work/intel
    mkdir "$intel"
    rev=d3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726
    url=https://raw.githubusercontent.com/intel/media-driver/$rev/media_driver/agnostic/gen12/hw/vdbox
    for name in "$base.h" "$base.cpp" "$impl"; do
        curl --fail --show-error --silent --retry 3 "$url/$name" -o "$intel/$name"
    done
else
    intel=$(realpath -e "${2:?intel/media-driver 24.4.4 media_driver/agnostic/gen12/hw/vdbox or --fetch}")
fi
[[ $(git hash-object "$intel/$base.h") == 14d17d0269d7cd493b1591aa2130302d3a219361 ]]
[[ $(git hash-object "$intel/$base.cpp") == 00c2f93e56c077f2fde4e30b3fd57a93276d12b6 ]]
[[ $(git hash-object "$intel/$impl") == 2028af5db06073a71a404eca05d75a0bc21012d9 ]]
# Exact Intel GetHevcBufferSize body except the unused lcusize and
# maxFrameSize locals and the unsupported CABAC stream-out case.
sed -n '985,1003p;1006,1155p;1173,1181p' "$intel/$impl" >"$work/size-method.inc"
printf 'Intel Gen12 HCP constructors and GetHevcBufferSize 24.4.4 verified\n'
sdkroot="$host/ff-sdk"
va="$host/libva"
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
if [[ ${3:-} == --private-ffmpeg6 ]]; then
    private=$(realpath -e "${4:?private FFmpeg 6.1.5 build}")
    va=$(realpath -e "${5:?staged libva 2.22}")
    sdkroot="$private/build"
    grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdkroot/config.h"
    grep -Fxq '#define CONFIG_HEVC_VAAPI_HWACCEL 1' "$sdkroot/config_components.h"
    grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+60$' "$sdkroot/libavcodec/version_major.h"
    grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
    libs=("$sdkroot"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
          "$private/libva.so.2" -Wl,-rpath,"$private")
    # A private direct-player build links the AV1 CPU reference into
    # the same static libavcodec, including for HEVC and AVC captures.
    if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdkroot/config_components.h"; then
        if [[ -f "$private/libdav1d.so" ]]; then
            libs+=("$private/libdav1d.so")
        else
            dav_flags=$(pkg-config --libs dav1d)
            read -r -a dav_libs <<<"$dav_flags"
            libs+=("${dav_libs[@]}")
        fi
    fi
fi
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
       -isystem "$va" -isystem "$intel" -I"$work"
       -I"$here" -I"$here/libva" -I"$here/../render" -I"$here/../hevc")
python3 -B "$testdir/control.py" "$host/mesa/src/intel/genxml" > "$work/control.inc"
# Keep the mock libavutil headers out of the FFmpeg runtime include path.
cp "$testdir/../run002-mock/KernelExport.h" "$testdir/../run002-buffer-lab/Drivers.h" \
    "$testdir/../run002-tiled/module.h" "$work/"
flags+=(-I"$here/.." -I"$here/../kernel")
if [[ -n ${3:-} && $3 != --private-ffmpeg6 ]]; then
    sdk=$(realpath -e "$3")
    while read -r sha name; do
        [[ $(git hash-object "$sdk/$name") == "$sha" ]]
    done < "$testdir/../run002-stream/ff6-headers.git"
    grep -Fxq '#define AV_HAVE_BIGENDIAN 0' "$sdk/libavutil/avconfig.h"
    grep -Fxq '#define AV_HAVE_FAST_UNALIGNED 1' "$sdk/libavutil/avconfig.h"
    g++ "${flags[@]}" -isystem "$sdk" -fsyntax-only "$testdir/main.cpp"
    echo 'FFmpeg 6.1.5 pinned headers compile PASS (no FFmpeg 6 runtime)'
fi
cd "$work"
g++ "${flags[@]}" -ffreestanding -mno-red-zone -O2 -Wframe-larger-than=768 \
    -x c++ -c -o hevc.o - <<'CPP'
#include "NativeHevcEngine.h"
using namespace n150_media;
extern "C" status_t submit_hevc(NativeHevcEngine& engine,const NativeHevcEngine::Memory& m,uint64_t serial)
{
	return engine.submit(m,serial);
}
extern "C" status_t wait_hevc(NativeHevcEngine& engine,const VideoTag& tag,VideoCompletion& result)
{
	return engine.wait(tag,250000000,result);
}
extern "C" bool read_hevc(NativeHevcEngine& engine,const VideoTag& tag,const LinearSurface& l,uint8_t* p,size_t n)
{
	return engine.read(tag,l,p,n);
}
extern "C" status_t close_hevc(NativeHevcEngine& engine) { return engine.close(); }
CPP
nm -u hevc.o >symbols
if grep -Ev ' U (memcpy|memcmp|memset)$' symbols; then
    echo 'Unexpected dependencies in freestanding HEVC object' >&2
    exit 1
fi
echo 'PASS freestanding HCP submit / wait / read / close'
objects=()
if [[ ${N150_HEVC_DESKTOP:-0} == 1 ]]; then
    flags+=(-DN150_VCS_HCP_TEST)
    d=$here/..
    kernel=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
        -I"$testdir/../run002-vcs-owner" -I"$testdir/../run002-mock"
        -I"$d" -DN150_DESKTOP_SESSION -I"$d/boot" -I"$d/owner" -I"$d/kernel"
        -I"$d/render" -I"$d/media" -I"$d/hevc" -I"$testdir/../run002-buffer-lab"
        -I"$testdir/../run002-tiled" -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1)
    g++ "${kernel[@]}" -ffreestanding -mno-red-zone -O2 -Wframe-larger-than=768 \
        -c "$testdir/desktop.cpp" -o desktop.o
    echo 'PASS freestanding HCP desktop owner and stack bound'
    g++ "${kernel[@]}" -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
        -DN150_VCS_HCP_TEST -c "$testdir/../run002-vcs-owner/main.cpp" \
        "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache}.cpp
    objects=(main.o NativeVtdImage.o NativeVcsEngine.o NativeCache.o)
fi
flags+=(-isystem "$sdkroot" -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all)
g++ "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
g++ "${flags[@]}" -no-pie "$testdir/main.cpp" "$intel/$base.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so \
    "${objects[@]}" "${libs[@]}" \
    -lm -pthread -ldl -o capture
ffmpeg -version | sed -n 1p
for bits in 8 10; do
    fmt=yuv420p
    if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
    for size in 128x80 176x144 1920x1080 3840x2160; do
        opts=keyint=6
        frames=12
        if [[ $size == 176x144 ]]; then
            opts+=:sao=0:temporal-mvp=0:ctu=32:qp=8
        elif [[ $size == 3840x2160 ]]; then
            frames=8
        fi
        opts=log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:bframes=0:scenecut=0:open-gop=0:$opts
        ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
            -i "testsrc2=size=$size:rate=30" -frames:v "$frames" -c:v libx265 \
            -x265-params "$opts" -threads 1 -pix_fmt "$fmt" -fflags +bitexact clip.mkv
        # This separate CPU process supplies pixels for the Tile Y check.
        # The VA parser still receives only the original compressed video.
        output=nv12
        if [[ $bits == 10 ]]; then output=p010le; fi
        ffmpeg -nostdin -loglevel error -xerror -threads 1 -filter_threads 1 -i clip.mkv \
            -threads 1 -pix_fmt "$output" -f rawvideo pipe:1 | ./capture clip.mkv "$bits" "$frames"
        if [[ ${N150_HEVC_DESKTOP:-0} == 1 && $size == 128x80 && $bits == 8 ]]; then
            ffmpeg -nostdin -loglevel error -xerror -threads 1 -filter_threads 1 -i clip.mkv \
                -threads 1 -pix_fmt "$output" -f rawvideo fault.raw
            for trial in cabac conceal pin root ring pte batch dummy tail nal stamp policy close; do
                N150_HEVC_FAULT=$trial ./capture clip.mkv "$bits" "$frames" <fault.raw >fault.log
                grep -F "PASS HCP desktop fault=$trial " fault.log
            done
        fi
    done
done
echo 'PASS host VA capture / HCP comparison (ASan+UBSan). CPU Tile Y only, device NOT RUN.'
