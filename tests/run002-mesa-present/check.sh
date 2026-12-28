#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
include=()
if [[ -n ${KHRONOS_HEADERS:-} ]]; then include=(-isystem "$KHRONOS_HEADERS"); fi
base=experiments/run002
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all
	"${include[@]}" -I"$base/rcs" -I"$base/render" -Itests/run002-buffer-lab -Itests/run002-mock)
if [[ ${1:-} == --scalar ]]; then flags+=(-U__SSE2__); fi
"${CXX:-g++}" "${flags[@]}" -Dgeteuid=lab_test_euid tests/run002-mesa-present/main.cpp \
	"$base/rcs/"{RcsStage,MesaImageQueue}.cpp "$base/render/BufferLabDriver.cpp" \
	"$base/app_server/"{N150ScreenDamage,N150TiledRenderer}.cpp \
	-Wl,--wrap=open,--wrap=close,--wrap=ioctl -l:libEGL.so.1 -l:libGL.so.1 -o "$work/check"
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
"$work/check"
