#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
here=$(cd "$(dirname "$0")" && pwd)
lab=$here/../../../tests/run002-buffer-lab
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
include=()
if [[ -n ${KHRONOS_HEADERS:-} ]]; then include=(-isystem "$KHRONOS_HEADERS"); fi
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all "${include[@]}" -I"$here" -I"$lab" -I"$lab/../run002-mock" \
	-I"$here/../render" -Dgeteuid=lab_test_euid "$here"/RcsStage.cpp \
	"$here"/../render/BufferLabDriver.cpp "$here"/gl-exchange.cpp \
	-l:libEGL.so.1 -l:libGL.so.1 -l:libX11.so.6 -o "$work/check"
run_exchange() {
	"$work/check"
	"$work/check" --pipeline-yield
	"$work/check" --pipeline
	rc=0
	"$work/check" --require-iris || rc=$?
	test "$rc" = 77 || return 1
	echo "PASS software renderer refused as Iris (77)"
	if [[ ${1:-} == --window ]]; then
		xvfb-run -a -s '-screen 0 1280x800x24 -nolisten tcp' "$work/check" --window
	fi
}
run_exchange "$@" | tee "$work/log"
python3 -B "$here/check-gl-log.py" "$work/log" "$@"
