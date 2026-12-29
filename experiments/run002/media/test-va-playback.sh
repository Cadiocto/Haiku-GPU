#!/bin/bash
# SPDX-License-Identifier: MIT
# Private Linux VA and FFmpeg build. No device or installed player is used.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ff=$(cd "${1:?pass FFmpeg n6.1.5 checkout}" && pwd)
va=$(cd "${2:?pass libva/stage.sh output src/libs/n150_va}" && pwd)
rev=a44ab44236a99ae26594fb3e14fe0c956210673d
test "$(git -C "$ff" rev-parse HEAD)" = "$rev"
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
extra=()
targets=(libavutil/libavutil.a)
os=
if [[ $# == 3 ]]; then
	os=$(cd "$3" && pwd)
	extra=(--enable-decoder=h264,hevc,vp9,av1
		--enable-hwaccel=h264_vaapi,hevc_vaapi,vp9_vaapi,av1_vaapi
		--enable-demuxer=matroska --enable-protocol=file)
	targets+=(libavcodec/libavcodec.a libavformat/libavformat.a)
elif [[ $# != 2 ]]; then
	echo "Expected FFmpeg checkout, staged libva and optionally RenkuOS checkout" >&2
	exit 2
fi
if [[ -z $os && ${N150_TEST_HCP_FILE:-0} == 1 ]]; then
	echo "The HCP file test requires the RenkuOS checkout as the third argument" >&2
	exit 2
fi
pcdirs=$work
if [[ -n ${N150_DIRECT_HOST:-} ]]; then
	# Separate opt-in Linux harness. Its plugin needs PIC, MOV supports
	# the 90 kHz time base and dav1d supplies the software AV1 reference.
	if [[ -z $os ]]; then echo "Direct tests require the RenkuOS checkout" >&2; exit 2; fi
	direct=$(realpath -e "$N150_DIRECT_HOST")
	pcdirs=$work:$(pkg-config --print-errors --variable=pcfiledir dav1d)
	extra+=(--enable-pic --extra-cflags=-fPIC --enable-demuxer=mov
		--enable-libdav1d --enable-decoder=libdav1d)
fi
cd "$work"
"${CC:-cc}" -shared -fPIC -O2 -DHAVE_SECURE_GETENV -include "$va/config.h" \
	-I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
	-Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -ldl -o libva.so.2
ln -s libva.so.2 libva.so
bash "$here/test-va-vld.sh" "$va" "$work"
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
if [[ -n $os ]]; then
	git apply --whitespace=error-all "$here/ffmpeg-native/av1-minimal.patch" \
		"$here/ffmpeg-native/renku-vaapi.patch"
fi
PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$pcdirs" ./configure --disable-everything --disable-x86asm \
	--disable-programs --disable-autodetect --disable-debug --disable-doc \
	--disable-network --enable-vaapi "${extra[@]}" >configure.log || { tail -30 configure.log; exit 1; }
grep -Fx '#define CONFIG_VAAPI 1' config.h
make -s -j"${JOBS:-2}" "${targets[@]}" >build.log || { tail -30 build.log; exit 1; }
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all -isystem "$work/build" -isystem "$va" \
	"$here/../../../tests/run002_va_playback.cpp" libavutil/libavutil.a \
	"$work/libva.so.2" -Wl,-rpath,"$work" -lm -pthread -ldl -o "$work/test"
LD_LIBRARY_PATH="$work" "$work/test"
if [[ -n $os ]]; then
	grep -Fx '#define HAVE_VAAPI_RENKU 1' config.h
	"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -O2 -isystem "$work/build" -isystem "$va" \
		"$here/../../../tests/run002_va_connection.c" libavutil/libavutil.a \
		-Wl,--wrap=avpriv_open,--wrap=vaGetDisplayRenkuN150,--wrap=vaGetDisplayRenkuN150IP,--wrap=vaGetDisplayRenkuN150HCP \
		"$work/libva.so.2" -Wl,-rpath,"$work" -lm -pthread -ldl -o "$work/connection"
	LD_LIBRARY_PATH="$work" "$work/connection"
	if [[ ${N150_TEST_HCP_FILE:-0} == 1 ]]; then
		bash "$here/../../../tests/run002-hcp-file/check.sh" "$work" "$va"
	fi
	if [[ -n ${N150_DIRECT_HOST:-} ]]; then
		N150_DIRECT_FFMPEG6="$work" N150_DIRECT_VA="$va" N150_TEST_VA_TRANSFER=1 \
			bash "$here/../../../tests/run002-tl18-desktop/check-direct.sh" "$direct" "$os"
		exit 0
	fi
	bash "$here/test-va-streams.sh" "$os" "$va" "$work"
	# The TL18 component run uses the same pinned private 6.1.5 build
	# for both processes. Keep the system FFmpeg command as encoder only.
	if [[ ${N150_MEDIAKIT_STREAM:-${TL18_PROFILE:-0}} == 1 ]]; then
		bash "$here/../../../tests/run002-stream/check.sh" --private-ffmpeg6 "$os" "$va" "$work"
		bash "$here/test-avc-idr.sh" "$va" "$work"
		# Use the exact same staged libva and patched FFmpeg objects as
		# the Media Kit client, before the disposable build is removed.
		video="$here/../../../tests/run002-tl18-video"
		bash "$video/ihd/check.sh" "$va" "$work"
		bash "$video/tiles/check.sh" "$va" "$work/build" "$work"
		bash "$video/authority/check.sh" "$work" "$va"
	fi
fi
