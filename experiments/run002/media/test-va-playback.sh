#!/bin/bash
# SPDX-License-Identifier: MIT
# Private Linux build. No device, installed library or player is used.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ff=$(cd "${1:?pass FFmpeg n6.1.5 checkout}" && pwd)
va=$(cd "${2:?pass libva/stage.sh output src/libs/n150_va}" && pwd)
rev=a44ab44236a99ae26594fb3e14fe0c956210673d
test "$(git -C "$ff" rev-parse HEAD)" = "$rev"
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
"${CC:-cc}" -shared -fPIC -O2 -DHAVE_SECURE_GETENV -include "$va/config.h" \
	-I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
	-Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -ldl -o libva.so.2
ln -s libva.so.2 libva.so
cat >libva.pc <<PC
Name: libva
Description: private RUN002 libva
Version: 1.22.0
Libs: -L$work -lva
Cflags: -I$va
PC
mkdir build
cd build
git -C "$ff" archive "$rev" | tar -xf -
PKG_CONFIG_LIBDIR="$work" ./configure --disable-everything --disable-x86asm \
	--disable-programs --disable-autodetect --disable-debug --disable-doc \
	--disable-network --enable-vaapi >configure.log || { tail -30 configure.log; exit 1; }
grep -Fx '#define CONFIG_VAAPI 1' config.h
make -s -j"${JOBS:-2}" libavutil/libavutil.a >build.log || { tail -30 build.log; exit 1; }
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all -isystem "$work/build" -isystem "$va" \
	"$here/../../../tests/run002_va_playback.cpp" libavutil/libavutil.a \
	"$work/libva.so.2" -Wl,-rpath,"$work" -lm -pthread -ldl -o "$work/test"
LD_LIBRARY_PATH="$work" "$work/test"
