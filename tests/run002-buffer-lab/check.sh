#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
	-fno-sanitize-recover=all -Itests/run002-buffer-lab -Itests/run002-mock \
	-Iexperiments/run002/render -Dgeteuid=lab_test_euid tests/run002-buffer-lab/control.cpp \
	experiments/run002/render/BufferLabDriver.cpp -o "$work/control"
"$work/control"
