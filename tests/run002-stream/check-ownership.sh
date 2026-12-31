#!/bin/bash
# SPDX-License-Identifier: MIT
# Real FFmpeg VLD worker + synthetic Renku libva transport, no device access.
set -euo pipefail
export LC_ALL=C
if [[ $# != 2 && $# != 3 ]]; then
    echo "usage: $0 FF7_SDK LIBVA_2_22_SDK [--baseline-148]" >&2
    exit 2
fi
sdk=$(realpath -e "$1"); va=$(realpath -e "$2")
if [[ $# == 3 && $3 != --baseline-148 ]]; then exit 2; fi
grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+61$' "$sdk/libavcodec/version_major.h"
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
tests=$(cd "$(dirname "$0")" && pwd -P)
here=$(cd "$tests/../../experiments/run002/media" && pwd -P)
repo=$(git -C "$tests" rev-parse --show-toplevel)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
ulimit -c 0
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I"$tests/.."
    -isystem "$sdk" -isystem "$va" -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_STREAM_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 -lm -pthread -ldl)
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" \
    -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
buildWorker() {
    "${CXX:-g++}" -I"$1" "${flags[@]}" -no-pie "$tests/ownership.cpp" \
        -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
        -Wl,--wrap=avcodec_receive_frame,--wrap=vaSyncSurface2,--wrap=vaMapBuffer ./renku_iHD_drv_video.so \
        "${libs[@]}" -o "$2"
}
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
    -frames:v 16 -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 1 \
    -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 clip.mkv
buildWorker "$here" ownership
./ownership clip.mkv
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
    -frames:v 2 -c:v libvpx-vp9 -pix_fmt yuv420p -lag-in-frames 0 -auto-alt-ref 0 -threads 1 copy.mkv
python3 -B "$tests/copy-ownership.py" copy.mkv
if [[ $# == 3 ]]; then
    mkdir baseline
    git -C "$repo" show b76af168dd48ec9fbed5582053f9ed7c1940cc90:experiments/run002/media/Run002StreamWorker.h \
        > baseline/Run002StreamWorker.h
    buildWorker "$work/baseline" old-ownership
    # Cases 2..7 are the six new identity/refusal tests; confirm the old
    # implementation reaches each injected test before rejecting its verdict.
    python3 -B - <<'PY'
import subprocess
for n in range(2, 8):
    p = subprocess.run(['./old-ownership','clip.mkv',str(n)], capture_output=True, text=True)
    code = f'FRAME_IDENTITY_CASE case={n} '
    assert p.returncode == -6 and code in p.stderr and 'Assertion' in p.stderr, (n,p.returncode,p.stderr)
    print(f'BASELINE_148_IDENTITY_FAILURE_REPRODUCED case={n}')
PY
    python3 -B "$tests/copy-ownership.py" copy.mkv --baseline
fi
