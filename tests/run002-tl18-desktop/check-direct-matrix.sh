#!/bin/bash
# SPDX-License-Identifier: MIT
# Host-only direct-window codec matrix, using its synthetic ioctl transport.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
if [[ $# != 3 && $# != 4 ]]; then
    echo "usage: $0 FF7_SDK LIBVA_2_22_SDK KHRONOS_HEADERS [BASELINE_SHA]" >&2
    exit 2
fi
sdk=$(realpath -e "$1"); va=$(realpath -e "$2"); gl=$(realpath -e "$3")
baseline=${4:-}
grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+61$' "$sdk/libavcodec/version_major.h"
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
tests=$(cd "$(dirname "$0")" && pwd -P)
here=$(cd "$tests/../../experiments/run002/media" && pwd -P)
repo=$(git -C "$tests" rev-parse --show-toplevel)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# A baseline failure intentionally exits the test worker. Keep the temporary
# directory small; a crash dump is never a project artifact.
ulimit -c 0
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I"$tests/.."
    -isystem "$sdk" -isystem "$va" -isystem "$gl"
    -idirafter "$tests/../run002-mock" -I"$here/../rcs" -I"$here" -I"$here/libva" -I"$here/../render")
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 -ldl)
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" \
    -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
buildWorker() {
    # The test wrapper only changes the valid AVFrame's visible/coded metadata.
    # All media queries and execution in the host fixture use synthetic ioctls.
    "${CXX:-g++}" -I"$1" "${flags[@]}" -no-pie "$tests/direct-worker.cpp" \
        "$tests/direct-matrix-coded.cpp" "$here/../app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create,--wrap=nanosleep \
        -Wl,--wrap=avcodec_get_hw_frames_parameters,--wrap=avcodec_receive_frame \
        ./renku_iHD_drv_video.so "${libs[@]}" -o worker
}
buildWorker "$here/../app_server"
run002_consume_clip() {
    python3 -B "$tests/direct-matrix.py" clip.mkv
}
source "$here/generate-clips.sh"
# Same 1080p stream with a coded 1088-row pool and explicit crop_bottom=8.
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=1920x1080:rate=30 \
    -vf setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv \
    -frames:v 16 -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 1 \
    -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 clip1080.mkv
python3 -B "$tests/direct-matrix.py" clip1080.mkv
# Optional reproduction of the original defect. Only the receiver header is
# restored in a disposable copy, never the tracked tree. Use the pinned base
# commit named in DIRECT-MATRIX-RU.md, not an arbitrary previous implementation.
if [[ -n "$baseline" ]]; then
    [[ $baseline == f88bcffcc8d774dbba134ec9044cee13b8747a06 ]]
    cp -R "$here/../app_server" baseline-app
    git -C "$repo" show "$baseline:experiments/run002/app_server/N150DirectWorker.h" \
        > baseline-app/N150DirectWorker.h
    buildWorker "$work/baseline-app"
    python3 -B "$tests/direct-matrix.py" --baseline clip1080.mkv
fi
echo 'DIRECT_CODEC_MATRIX=PASS profiles=7 frames=112 explicit_crop_frames=16 SYNTHETIC=1 VCS=NOT_RUN SCANOUT=NOT_RUN'
