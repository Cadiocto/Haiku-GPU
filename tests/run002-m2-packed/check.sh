#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
"${CXX:-g++}" -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined \
    -fno-sanitize-recover=all -ffunction-sections -Wl,--gc-sections \
    -Itests/run002-mock -I"$base" tests/run002-m2-packed/guards.cpp \
    "$base/PinnedCopyMemory.cpp" -o "$work/guards"
"$work/guards"
N150_PACKED_DESKTOP=1 bash tests/run002-m2/check.sh --desktop
