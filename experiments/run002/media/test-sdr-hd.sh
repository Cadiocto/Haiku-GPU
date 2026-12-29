#!/bin/bash
# SPDX-License-Identifier: MIT
# FFmpeg 7 host. Decoding and pipe waits are outside the measured region.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
sdk=$(realpath -e "${1:?pass FFmpeg 7.1.6 headers}")
n=${FRAMES:-124}
[[ $n =~ ^[1-9][0-9]{1,4}$ ]] && (( n<=10000 )) || exit 2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O3 -I"$here" -isystem "$sdk" \
	"$here/../../../tests/run002_sdr_hd.cpp" -l:libswscale.so.8 -l:libavutil.so.59 -o "$tmp/sdr"
cd "$tmp"
ff=(ffmpeg -nostdin -y -loglevel error -threads 1 -filter_threads 1)
for surface in nv12 p010le; do
	if [[ $surface == nv12 ]]; then
		fmt=yuv420p
		encoder=(libx264 -preset veryfast -profile:v high)
	else
		fmt=yuv420p10le
		encoder=(libx265 -preset ultrafast -x265-params pools=none:frame-threads=1:log-level=error)
	fi
	"${ff[@]}" -f lavfi -i "testsrc2=size=1920x1080:rate=30,format=$fmt" -frames:v "$n" \
		-vf "scale=in_range=tv:out_range=pc" -c:v "${encoder[@]}" -threads 1 \
		-color_range pc -colorspace bt709 -color_trc bt709 -color_primaries bt709 clip.mkv
	test "$(ffprobe -v error -select_streams v:0 -show_entries stream=color_range,color_space \
		-of csv=p=0 clip.mkv)" = pc,bt709
	"${ff[@]}" -hwaccel none -i clip.mkv -threads 1 -fps_mode passthrough \
		-vf "scale=in_range=pc:out_range=pc" -pix_fmt "$surface" -f rawvideo - | ./sdr "$surface" "$n"
done
