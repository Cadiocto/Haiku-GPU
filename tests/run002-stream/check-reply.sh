#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the in-tree or freshly staged client. Requires host FFmpeg 7.
set -euo pipefail
tests=$(cd "$(dirname "$0")" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
src=$(realpath -e "${2:-$tests/../../experiments/run002/media}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -I"$src" -isystem "$host/ff-sdk" \
    -DN150_TEST_STREAM_PROGRAM="\"$work/client\"" "$tests/reply.cpp" \
    -Wl,--wrap=read,--wrap=av_frame_get_buffer -l:libavutil.so.59 -ldl -o "$work/client"
"$work/client"
