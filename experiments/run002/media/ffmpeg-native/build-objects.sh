#!/bin/bash
# SPDX-License-Identifier: MIT
# Compile the native device adapter and four FFmpeg VAAPI hwaccel objects.
# This is not a complete FFmpeg library, codec run or an iHD build.
set -euo pipefail
ff=$(cd "${1:?pass patched FFmpeg n6.1.5 checkout}" && pwd)
os=$(cd "${2:?pass pinned built RenkuOS checkout}" && pwd)
gcc=$(realpath -s "${3:?pass x86_64-unknown-haiku-gcc executable}")
out=$(mkdir -p "${4:?pass output directory}"; cd "$4"; pwd)
test "$(git -C "$ff" rev-parse HEAD)" = a44ab44236a99ae26594fb3e14fe0c956210673d
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
dev="${N150_DEVELOP:-$os/generated.x86_64/objects/haiku/x86_64/packaging/packages_build/minimum/hpkg_-haiku_devel.hpkg/contents/develop}"
libroot="$os/generated.x86_64/objects/haiku/x86_64/release/system/libroot"
native="$os/generated.x86_64/objects/haiku/x86_64/release/libs/n150_va"
va="$os/src/libs/n150_va"
test -f "$dev/lib/start_dyn.o"
test -f "$native/libva.so.2"
test -f "$va/va/va_renku.h"
mkdir -p "$out"/{pkg,build}
cat >"$out/pkg/libva.pc" <<PC
Name: libva
Description: native RenkuOS candidate libva core
Version: 2.22.0
Libs: -L$native -l:libva.so.2
Cflags: -I$va
PC
cpu=()
pcdirs=$out/pkg
if [[ -n ${6:-} ]]; then
    # Haiku names threads through OS.h, which also includes StorageDefs.h.
    bash "$(dirname "$0")/build-dav1d.sh" "$6" "$out/dav1d" "$gcc" \
        -I"$dev"/headers{,/glibc,/posix,/os,/os/kernel,/os/support,/os/storage}
    cpu=(--enable-libdav1d --enable-decoder=libdav1d)
    pcdirs=$pcdirs:$out/dav1d
fi
cd "$out/build"
PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$pcdirs" "$ff/configure" --arch=x86_64 --target-os=haiku \
 --enable-cross-compile --pkg-config="$(command -v pkg-config)" --cross-prefix="${gcc%gcc}" \
 --disable-x86asm --disable-autodetect --disable-everything --disable-programs --disable-doc --disable-stripping --disable-debug \
 --disable-network --disable-pthreads --enable-shared --disable-static --enable-vaapi \
 --enable-decoder=h264,hevc,vp9,av1 "${cpu[@]}" --enable-hwaccel=h264_vaapi,hevc_vaapi,vp9_vaapi,av1_vaapi \
 --extra-cflags="-I$dev/headers -I$dev/headers/glibc -I$dev/headers/posix -I$dev/headers/os -I$dev/headers/os/kernel -I$dev/headers/os/support" \
 --extra-ldflags="-B$dev/lib/ -L$dev/lib -L$libroot -Wl,-rpath-link,$libroot"
grep -q '^#define HAVE_VAAPI_RENKU 1$' config.h
for codec in H264 HEVC VP9 AV1; do grep -q "^#define CONFIG_${codec}_VAAPI_HWACCEL 1$" config_components.h; done
if (( ${#cpu[@]} )); then
    grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' config_components.h
    for codec in h264 hevc vp9 av1 libdav1d; do
        grep -Fq "&ff_${codec}_decoder," libavcodec/codec_list.c
    done
fi
make -j5 libavutil/hwcontext_vaapi.o libavcodec/vaapi_h264.o libavcodec/vaapi_hevc.o \
	libavcodec/vaapi_vp9.o libavcodec/vaapi_av1.o
if [[ "${5:-}" == "--link" ]]; then
	make -j5 libavutil/libavutil.so libavcodec/libavcodec.so
fi
