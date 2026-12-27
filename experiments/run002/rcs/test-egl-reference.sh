#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux, Mesa surfaceless EGL 1.5 and desktop OpenGL 3.3. No device input.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
egl=$(realpath "${1:?pass Khronos EGL-Registry checkout}")
gl=$(realpath "${2:?pass Khronos OpenGL-Registry checkout}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
extract_headers() {
	local root=$1 rev=$2
	shift 2
	git -C "$root" archive "$rev" "$@" | tar -xf -
	echo "Headers $rev"
}
extract_headers "$egl" aa39a34729e6d20b0b982e279c351976a5c91075 api/EGL api/KHR
extract_headers "$gl" 6af574a14089ccfee87efe230ebcdd8742859813 api/GL/glcorearb.h
lab=$here/../../../tests/run002-buffer-lab
build() {
	"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
		-fno-sanitize-recover=all -isystem api -I"$here" -I"$lab" -I"$lab/../run002-mock" \
		-I"$here/../render" -Dgeteuid=lab_test_euid "$here"/RcsStage.cpp \
		"$here"/../render/BufferLabDriver.cpp "$@"
}
build "$lab"/rcs-upload.cpp -o upload
./upload
build "$here"/egl-reference.cpp -l:libEGL.so.1 -l:libGL.so.1 -o reference
LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true ./reference
