#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Usage: bash check-abi.sh OLD_CHECKOUT NEW_CHECKOUT KHRONOS_INCLUDE
set -eu
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cat > "$d/abi.cpp" <<'CPP'
#include "IrisClientApi.h"
#include <stdint.h>
#include <string_view>
#include <cstddef>
#include <cstdio>
#define private public
#include "RcsGlExchange.h"
#undef private
using namespace n150_gl;
int main() {
#define SHOW(o) printf(#o "=%zu ", size_t(o))
#define OFF(m) SHOW(offsetof(Exchange,m))
    SHOW(sizeof(Exchange)); SHOW(alignof(Exchange));
    OFF(fWriter); OFF(fReader); OFF(fTexture); OFF(fDraw); OFF(fSerial); OFF(fProduced); OFF(fConsumed); OFF(fState);
    SHOW(sizeof(Ticket)); SHOW(alignof(Ticket)); SHOW(offsetof(Ticket,texture)); SHOW(offsetof(Ticket,serial));
    puts("");
}
CPP
i=0
for dir in "$1" "$2"; do
    i=$((i+1))
    g++ -std=c++17 -Wall -Wextra -Werror -O2 -isystem "$3" -I"$dir/experiments/run002/rcs" "$d/abi.cpp" -ldl -o "$d/abi"
    "$d/abi" | tee "$d/log$i"
done
cmp "$d/log1" "$d/log2"
echo "PASS CXX_LAYOUT $(uname -m) HOST_ONLY"
