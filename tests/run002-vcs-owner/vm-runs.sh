#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the exact pinned implementation, substituting only the VM.
set -euo pipefail
export LC_ALL=C
os=${1:?RenkuOS Source}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
source_blob=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d:src/system/kernel/vm/vm.cpp
test "$(git -C "$os" rev-parse "$source_blob")" = ab365ef1498d163e2af36c4186ba30d2b20e8221
git -C "$os" show "$source_blob" > "$tmp/vm.cpp"
grep -Fq '"get_memory_map@@", "BASE"' "$tmp/vm.cpp"
{
    printf 'status_t\n'
    sed -n '/^get_memory_map_etc(team_id /,/^}$/p' "$tmp/vm.cpp"
    printf 'extern "C" int32\n'
    sed -n '/^__get_memory_map_haiku(const void\*/,/^}$/p' "$tmp/vm.cpp"
} > "$tmp/vm.inc"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -g -no-pie -fsanitize=address,undefined \
    -fno-sanitize-recover=all -I"$tmp" "$(dirname "$0")/vm-runs.cpp" -o "$tmp/verify"
"$tmp/verify"
