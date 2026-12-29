#!/bin/bash
# SPDX-License-Identifier: MIT
# Host regression. Run from a checkout with the staged private libva core.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
media=$(cd "$here/../../../experiments/run002/media" && pwd)
stage=$(cd "${1:?staged libva 2.22}" && pwd)
lib=$(cd "${2:?private libva.so.2 directory}" && pwd)
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$stage/va/va_version.h"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
    -no-pie -O2 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
    -I"$media/libva" -I"$media/../render" -isystem "$stage" \
    "$here/queue.cpp" "$media/libva/renku_iHD.cpp" -Wl,--wrap=ioctl \
    "$lib/libva.so.2" -Wl,-rpath,"$lib" -o "$tmp/queue"
"$tmp/queue"
