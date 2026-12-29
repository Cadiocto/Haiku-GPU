#!/bin/bash
# SPDX-License-Identifier: MIT
# Private AV1 software fallback, linked into libavcodec only. Portable C
# sources from dav1d 1.5.1 src/meson.build, 8 and 16 bpc, without assembly.
set -euo pipefail
export LC_ALL=C
source_dir=$(realpath -e "${1:?dav1d checkout}")
out=$(realpath -m "${2:?fresh build directory}")
gcc=${3:?gcc}
shift 3
[[ $gcc == *gcc ]]
pin=42b2b24fb8819f1ed3643aa9cf2a62f03868e3aa
test "$(git -C "$source_dir" rev-parse HEAD)" = "$pin"
mkdir -p "$out"/{src,objects}
test ! -e "$out/libdav1d.a" && test ! -e "$out/src/meson.build"
git -C "$source_dir" archive "$pin" | tar -xf - -C "$out/src"
cd "$out"
echo 'b327887de263238deaa80c34cdd2ff3e0ba1d35db585ce14a37ce3e74ee389e9  src/COPYING' | sha256sum --quiet -c -
grep -Fq "version: '1.5.1'," src/meson.build
# x86_64 little-endian RenkuOS. No host feature detection, CPU dispatch,
# glibc-specific thread extensions or dynamic loading.
cat >objects/config.h <<'CONFIG'
#pragma once
#define ARCH_X86 1
#define ARCH_X86_64 1
#define HAVE_ASM 0
#define CONFIG_8BPC 1
#define CONFIG_16BPC 1
#define CONFIG_LOG 1
#define HAVE_POSIX_MEMALIGN 1
#define HAVE_C11_GENERIC 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define TRIM_DSP_FUNCTIONS 1
CONFIG
echo '#define DAV1D_VERSION "1.5.1"' >objects/vcs_version.h
cflags=(-std=gnu11 -O2 -DNDEBUG -fPIC -fvisibility=hidden -DDAV1D_API=
    -Werror=implicit-function-declaration -Iobjects -Isrc -Isrc/include -Isrc/include/dav1d "$@")
objects=()
for file in src/src/*.c; do
    stem=${file##*/}
    if [[ $stem == *_tmpl.c ]]; then
        for depth in 8 16; do
            obj="objects/${stem%.c}-$depth.o"
            "$gcc" "${cflags[@]}" -DBITDEPTH=$depth -c "$file" -o "$obj"
            objects+=("$obj")
        done
    else
        obj="objects/${stem%.c}.o"
        "$gcc" "${cflags[@]}" -c "$file" -o "$obj"
        objects+=("$obj")
    fi
done
test "${#objects[@]}" = 51
"${gcc%gcc}ar" rcs libdav1d.a "${objects[@]}"
cat >dav1d.pc <<PC
Name: dav1d
Description: private AV1 fallback static archive
Version: 1.5.1
Libs: -L$out -ldav1d
Cflags: -I$out/src/include
PC
echo "N150_DAV1D_STATIC source=$pin portable_C=1 archive=libdav1d.a objects=51 target_execution=0"
