#!/bin/bash
# SPDX-License-Identifier: MIT
# Private Linux capture of FFmpeg VA 1.22 VLD inputs. No GPU device or output.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
va=$(cd "${1:?pass staged libva 2.22 headers}" && pwd -P)
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
if [[ ${2:-} == --host-ffmpeg7 ]]; then
	sdk=$(cd "${3:?pass FFmpeg 7.1.6 headers}" && pwd -P)
	libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
else
	work=$(cd "${2:?pass private test-va-playback.sh build directory}" && pwd -P)
	sdk=$work/build
	libs=("$work"/build/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
		"$work/libva.so.2" -Wl,-rpath,"$work")
fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
	-isystem "$va" -isystem "$sdk" -I"$here" -I"$here/libva" -I"$here/../render"
	-O2 -fsanitize=undefined -fno-sanitize-recover=all)
link=()
if [[ ${RUN002_AVC_ASAN:-0} == 1 ]]; then
	flags+=(-fsanitize=address -fno-omit-frame-pointer)
	link+=(-no-pie)
fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" \
	-Wl,--wrap=ioctl -o renku_iHD_drv_video.so
tests="$here/../../../tests"
kernel=(-I"$tests/run002-mock" -I"$tests/run002-buffer-lab" -I"$tests/run002-tiled"
	-I"$here/.." -I"$here/../kernel")
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" -c "$here/../kernel/NativeRenderDriver.cpp" -o driver.o
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" -c "$tests/run002_vld_session.cpp" -o session.o
if [[ -n ${N150_INTEL_MFX:-} ]]; then
	base="$N150_INTEL_MFX/mhw_vdbox_mfx_hwcmd_g12_X"
	[[ $(git hash-object "$base.h") == e49945fe92b7cc449b59fc6ad68c2f35c7da12ba ]]
	[[ $(git hash-object "$base.cpp") == 7c39bff3e25b469e17b5be45c0983486ac8ec7ff ]]
	cp "$base.h" "$base.cpp" .
	printf '#include <cstring>\n#define MOS_ZeroMemory(a,b) memset((a),0,(b))\n' >mos_utilities.h
	"${CXX:-g++}" "${flags[@]}" -c mhw_vdbox_mfx_hwcmd_g12_X.cpp -o intel.o
	link+=(-DN150_INTEL_MFX -I. intel.o)
fi
"${CXX:-g++}" "${flags[@]}" "${link[@]}" "$tests/run002_avc_idr.cpp" driver.o session.o \
	-Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so \
	"${libs[@]}" -lm -pthread -ldl -o idr
ffmpeg -version | sed -n 1p
for row in '128x80 1 1 2' '128x80 2 0 0' '128x80 3 1 2' '1920x1088 8 1 2' '3840x2160 16 1 2'; do
	read -r geometry slices cabac bf <<< "$row"
	ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
		-i "testsrc2=size=$geometry:rate=30" -frames:v 4 -c:v libx264 -profile:v high \
		-x264-params "slices=$slices:cabac=$cabac:bframes=$bf" -threads 1 -pix_fmt yuv420p \
		-fflags +bitexact clip.mkv
	sha256sum clip.mkv
	ffmpeg -nostdin -loglevel error -y -threads 1 -filter_threads 1 -i clip.mkv \
		-frames:v 1 -threads 1 -pix_fmt nv12 -f rawvideo cpu.nv12
	./idr clip.mkv "$slices"
done
