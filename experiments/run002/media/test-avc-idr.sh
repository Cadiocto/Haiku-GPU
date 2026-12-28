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
"${CXX:-g++}" "${flags[@]}" "${link[@]}" "$here/../../../tests/run002_avc_idr.cpp" \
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
	./idr clip.mkv "$slices"
done
