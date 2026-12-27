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
build_buffer_lab_test rcs-bound experiments/run002/{PinnedRcsMemory,rcs/RcsStage,rcs/RcsContext,GgttReservation,kernel/NativeRcsGgtt}.cpp
