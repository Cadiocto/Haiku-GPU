#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
sdk=$(cd "${1:?pass extracted FFmpeg 6.1.5-2 packages}" && pwd)
header=$(find "$sdk/develop/headers" -path '*/libavcodec/avcodec.h' -print -quit)
test -n "$header"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
	-fno-sanitize-recover=all -isystem "${header%/libavcodec/avcodec.h}" \
	"$here/../../../tests/run002_video_pump.cpp" -o "$work/test"
"$work/test"
