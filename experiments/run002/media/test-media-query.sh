#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -pthread \
	-fsanitize=undefined -fno-sanitize-recover=all -Itests/run002-mock \
	-Itests/run002-buffer-lab -Itests/run002-tiled -I"$base" \
	-I"$base/render" -I"$base/kernel" "$base/kernel/NativeRenderDriver.cpp" \
	tests/run002_media_query.cpp -o "$work/query"
"$work/query"
