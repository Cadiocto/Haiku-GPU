#!/bin/bash
# SPDX-License-Identifier: MIT
# Uses the selected host FFmpeg headers and matching runtime. Native CI can
# use the private FFmpeg 6.1 SDK/static libs with N150_DIRECT_FFMPEG6.
set -euo pipefail
export LC_ALL=C
sdk=$(realpath -e "${1:?FFmpeg SDK}")
tests=$(cd "$(dirname "$0")" && pwd -P)
here=$(cd "$tests/../../experiments/run002/media" && pwd -P)
libs=(-l:libavutil.so.59)
if [[ -n ${N150_DIRECT_FFMPEG6:-} ]]; then
    private=$(realpath -e "$N150_DIRECT_FFMPEG6")
    sdk=$private/build
    libs=("$sdk/libavutil/libavutil.a" "$private/libva.so.2" -Wl,-rpath,"$private" -lm -pthread -ldl)
else
    grep -Eq '^#define LIBAVUTIL_VERSION_MAJOR[[:space:]]+59$' "$sdk/libavutil/version.h"
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# Extract the exact production helper, not a second crop implementation.
sed -n '/^inline bool visibleCrop(AVFrame\* frame)/,/^}/p' "$here/Run002StreamWorker.h" > "$work/visible-crop.inc"
grep -q '^inline bool visibleCrop' "$work/visible-crop.inc"
grep -q 'Run002EnsureCpuFrame(frame,pool->sw_format)<0 || !visibleCrop(frame)' "$here/Run002StreamWorker.h"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -I"$here" -I"$work" -isystem "$sdk" "$tests/visible-crop.cpp" \
    "${libs[@]}" -o "$work/visible-crop"
"$work/visible-crop"
