#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the in-tree or freshly staged client on the same ABI as its worker.
set -euo pipefail
tests=$(cd "$(dirname "$0")" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
src=$(realpath -e "${2:-$tests/../../experiments/run002/media}")
sdk=$host/ff-sdk
libs=(-l:libavutil.so.59)
if [[ -n ${N150_DIRECT_FFMPEG6:-} ]]; then
    private=$(realpath -e "$N150_DIRECT_FFMPEG6")
    sdk=$private/build
    libs=("$sdk/libavutil/libavutil.a" "$private/libva.so.2" -Wl,-rpath,"$private" -lm -pthread)
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
copy=()
if [[ -f "$src/N150DirectProtocol.h" ]]; then copy=(-DN150_STAGED_COPY -Wl,--export-dynamic-symbol=n150_player_claim_v2); fi
"${CXX:-g++}" "${copy[@]}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -I"$src" -isystem "$sdk" \
    -DN150_TEST_STREAM_PROGRAM="\"$work/client\"" "$tests/reply.cpp" \
    -Wl,--wrap=read,--wrap=av_frame_get_buffer "${libs[@]}" -ldl -o "$work/client"
"$work/client"
