#!/bin/bash
# SPDX-License-Identifier: MIT
# Portable GMM resource accounting, not an accelerated renderer/video driver.
set -euo pipefail
up=$(cd "${1:?pass patched GmmLib checkout}" && pwd)
os=$(cd "${2:?pass pinned built RenkuOS checkout}" && pwd)
cxx=$(realpath "${3:?pass x86_64-unknown-haiku-g++ executable}")
out=$(mkdir -p "${4:?pass output directory}"; cd "$4"; pwd)
cmake="${CMAKE:-cmake}"
ninja="${NINJA:-ninja}"
test "$(git -C "$up" rev-parse HEAD)" = 6ea2f1d66b7904ce004d940a5ed157e485066a52
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
dev="$os/generated.x86_64/objects/haiku/x86_64/packaging/packages_build/minimum/hpkg_-haiku_devel.hpkg/contents/develop"
sys="$os/generated.x86_64/build_packages/gcc_syslibs-13.3.0_2023_08_10-6-x86_64/lib"
libroot="$os/generated.x86_64/objects/haiku/x86_64/release/system/libroot"
test -f "$dev/lib/start_dyn.o" && test -f "$libroot/libroot.so" && test -d "$sys"
inc="-idirafter $dev/headers -idirafter $dev/headers/glibc -idirafter $dev/headers/posix -idirafter $dev/headers/os -idirafter $dev/headers/os/kernel -idirafter $dev/headers/os/support -idirafter $dev/headers/bsd"
links="-B$dev/lib/ -L$dev/lib -L$libroot -L$sys -Wl,-rpath-link,$sys -Wl,-z,noexecstack"
"$cmake" -S "$up" -B "$out" -G Ninja -DCMAKE_MAKE_PROGRAM="$(command -v "$ninja")" \
	-DCMAKE_SYSTEM_NAME=Haiku -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
	-DCMAKE_C_COMPILER="${cxx%g++}gcc" -DCMAKE_CXX_COMPILER="$cxx" -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="$inc $links" -DCMAKE_CXX_FLAGS="$inc $links"
"$cmake" --build "$out" --target Source/GmmLib/libigdgmm.so.12 --parallel 5
readelf -W -l "$out/Source/GmmLib/libigdgmm.so.12" | grep 'GNU_STACK.* RW '
self=$(cd "$(dirname "$0")" && pwd)
"$cxx" -std=c++11 -I"$up/Source/GmmLib/inc" -I"$up/Source/inc" -I"$up/Source/inc/common" \
	$inc $links -L"$out/Source/GmmLib" "$self/layout-smoke.cpp" -ligdgmm \
	-o "$out/n150-gmm-layout-smoke"
