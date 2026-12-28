#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
build_buffer_lab_test() {
	local name=$1
	shift
	"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
		-fno-sanitize-recover=all -Itests/run002-buffer-lab -Itests/run002-mock \
		-Iexperiments/run002 -Iexperiments/run002/rcs -Iexperiments/run002/render \
		-Dgeteuid=lab_test_euid "tests/run002-buffer-lab/$name.cpp" \
		experiments/run002/render/BufferLabDriver.cpp "$@" -o "$work/$name"
	"$work/$name"
}
build_buffer_lab_test control
build_buffer_lab_test rcs-upload experiments/run002/rcs/RcsStage.cpp
# Link both real driver hooks without colliding module entry points.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-fno-sanitize-recover=all -Itests/run002-buffer-lab -Itests/run002-mock \
	-Itests/run002-tiled -Iexperiments/run002 -Iexperiments/run002/render -Iexperiments/run002/kernel \
	-Dfind_device=render_find_device -Dpublish_devices=render_publish_devices \
	-Dinit_driver=render_init_driver -Duninit_driver=render_uninit_driver \
	-Dinit_hardware=render_init_hardware -Dapi_version=render_api_version \
	-c experiments/run002/kernel/NativeRenderDriver.cpp -o "$work/render.o"
build_buffer_lab_test rcs-bound -Itests/run002-tiled "$work/render.o" experiments/run002/{PinnedRcsMemory,rcs/RcsStage,rcs/RcsContext,GgttReservation,kernel/NativeRcsGgtt}.cpp
