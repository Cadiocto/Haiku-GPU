#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -g -fsanitize="${SANITIZE:-undefined}" \
 -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -Itests/run002-mock -I"$d" -I"$d/kernel" \
 tests/run002-frame-native/main.cpp "$d/kernel/"{NativeFrameArena,NativeVtdImage}.cpp \
 "$d/"{PinnedCopyMemory,FrameRing}.cpp -o "$tmp/test"
"$tmp/test"
