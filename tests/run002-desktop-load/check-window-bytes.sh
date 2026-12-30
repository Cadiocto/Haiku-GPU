#!/bin/bash
# SPDX-License-Identifier: MIT
# Optional argument provides pinned libroot sources for a Linux microbenchmark.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tests/run002-desktop-load
r=experiments/run002
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections
    -I"$r/app_server" -I"$r/render" -I"$r" -Itests/run002-mock -no-pie)
if [[ ${SANITIZE:-} ]]; then
    flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
"${CXX:-g++}" "${flags[@]}" -U__SSE2__ "$d/window-bytes.cpp" -o "$tmp/scalar"
"$tmp/scalar"
if [[ $# == 1 ]]; then
    src="$1/src/system/libroot/posix/string/memcmp.c"
    echo "4c3ba1510dff2a1ac0ab9dc5702001623e37a597bb4f9bddbfb0cef89d88034a  $src" | sha256sum --quiet -c -
    sed 's/^memcmp(/renku_memcmp(/' "$src" > "$tmp/memcmp.c"
    "${CC:-gcc}" -std=c11 -O2 -Daddr_t=uintptr_t -fno-builtin -c "$tmp/memcmp.c" -o "$tmp/memcmp.o"
    flags+=(-DTIMING "$tmp/memcmp.o")
fi
"${CXX:-g++}" "${flags[@]}" "$d/window-bytes.cpp" -o "$tmp/native"
"$tmp/native"
