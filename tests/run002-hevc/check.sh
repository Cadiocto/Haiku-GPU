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
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
       -isystem "$host/libva" -isystem "$intel" -I"$work"
       -I"$here" -I"$here/libva" -I"$here/../render" -I"$here/../hevc")
if [[ -n ${3:-} ]]; then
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
printf '#include "HevcHcp.h"\n' | g++ "${flags[@]}" -ffreestanding -fsyntax-only -x c++ -
flags+=(-isystem "$host/ff-sdk" -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all)
g++ "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
g++ "${flags[@]}" -no-pie "$testdir/main.cpp" "$intel/$base.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so \
    -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 \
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
        # Independently check the stream. CPU output never enters the VLD test.
        ffmpeg -nostdin -loglevel error -xerror -threads 1 -i clip.mkv -f null -
        ./capture clip.mkv "$bits" "$frames"
    done
done
echo 'PASS host VA capture / HCP comparison (ASan+UBSan). GPU submission and pixel readback NOT RUN.'
