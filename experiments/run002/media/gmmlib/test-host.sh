#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86-64, SSE4.1. Isolate the source export from the donor checkout.
# Test the kernel-independent layout calculator only. Nothing is installed.
set -euo pipefail
export LC_ALL=C
media=$(cd "$(dirname "$0")/.." && pwd)
up=$(realpath "${1:?pass Intel gmmlib checkout}")
pin=6ea2f1d66b7904ce004d940a5ed157e485066a52
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/src"
git -C "$up" archive "$pin" | tar -xf - -C "$work/src"
cd "$work/src"
git apply "$media/gmmlib/renku-posix.patch"
echo "GmmLib $pin Linux host"
inc=(-ISource/GmmLib -ISource/GmmLib/{inc,Utility,Utility/GmmLog,GlobalInfo,Texture,Resource,Platform} -ISource/inc -ISource/inc/{common,umKmInc} -ISource/Common -ISource/Common/AssertTracer)
opts=(-fPIC -O1 -fno-strict-aliasing -msse4.1 -DUSE_MMX -DUSE_SSE -DUSE_SSE2 -DUSE_SSE3 -DUSE_SSSE3 -D_RELEASE -DNDEBUG -D_ATL_NO_WIN_SUPPORT -DSMALL_POOL_ALLOC -D__GMM -D__GFX_MACRO_C__ -DUNUSED_ISTDLIB_MT -D__UMD -DGMM_UNIFY_DAF_API -DISTDLIB_UMD -DGMM_UNIFIED_LIB -DGMM_LIB_DLL -DGMM_LIB_DLL_EXPORTS -D_X64)
mkdir -p ../gmmobj
gcc -include limits.h "${inc[@]}" "${opts[@]}" -c Source/GmmLib/Utility/CpuSwizzleBlt/CpuSwizzleBlt.c -o ../gmmobj/blt.o
find Source -name '*.cpp' ! -path '*/ULT/*' -print0 | xargs -P 3 -0 -I% bash -c 'p=$1; shift; g++ -std=c++14 "$@" -c "$p" -o "../gmmobj/${p//\//_}.o"' _ % "${inc[@]}" "${opts[@]}"
g++ -shared -pthread -Wl,-z,defs,-z,noexecstack -o ../gmmobj/libigdgmm.so ../gmmobj/*.o
g++ -std=c++14 "${inc[@]}" "$media/gmmlib/layout-smoke.cpp" -L../gmmobj -Wl,-rpath,"$PWD/../gmmobj" -ligdgmm -o ../gmmobj/layout
../gmmobj/layout
