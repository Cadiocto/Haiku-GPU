#!/bin/bash
# SPDX-License-Identifier: MIT
# Optional host-only test. No VA device, native application or display.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all "$here/../../../tests/run002_media_frames.cpp" -o "$work/check"
width=96 height=64 frames=6 player=
audio=()
output=()
# --panel exercises the exact portrait target geometry with one full frame
# per stream. The optional libavutil check uses the small padded fixtures.
if [[ ${1:-} == --panel ]]; then
	test "$#" -eq 1
	width=1920 height=1200 frames=1
	"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
		-fno-sanitize-recover=all -I"$here" "$here/../../../tests/run002_yuv_blocks.cpp" -o "$work/blocks"
	"$work/blocks"
elif [[ ${1:-} == --player ]]; then
	test "$#" -eq 2
	player=$(realpath "$2")
	test -x "$player"
	audio=(-f lavfi -i sine=sample_rate=48000:duration=0.4 -c:a pcm_s16le)
	output=(rgb32.raw)
elif [[ $# -gt 0 ]]; then
	# Optionally supply the FFmpeg n6.1.5 source tree with libavutil built.
	sdk=$(realpath "$1")
	test "$(git -C "$sdk" rev-parse HEAD)" = a44ab44236a99ae26594fb3e14fe0c956210673d
	"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
		-fno-sanitize-recover=all -isystem "$sdk" "$here/../../../tests/run002_avframe_playback.cpp" \
		"$sdk/libavutil/libavutil.a" -lm -pthread -ldl -o "$work/play"
fi
size=${width}x${height}
cd "$work"
ff=(ffmpeg -y -nostdin -hide_banner -loglevel error -filter_threads 1)
for bits in 8 10; do
	planar=yuv420p
	surface=nv12
	if [[ $bits == 10 ]]; then
		planar=yuv420p10le
		surface=p010le
	fi
	"${ff[@]}" -f lavfi -i "testsrc2=size=$size:rate=30000/1001,format=$planar" \
		-frames:v "$frames" -threads 1 -f rawvideo source.raw
	for codec in h264 hevc vp9 av1; do
		case "$codec" in
			h264) encoder=(libx264 -qp 0) ;;
			hevc) encoder=(libx265 -x265-params lossless=1:pools=none:frame-threads=1:log-level=error) ;;
			vp9) encoder=(libvpx-vp9 -lossless 1) ;;
			av1) encoder=(libaom-av1 -crf 0 -b:v 0 -cpu-used 8) ;;
		esac
		"${ff[@]}" -f rawvideo -video_size "$size" -framerate 30000/1001 -pixel_format "$planar" \
			-i source.raw "${audio[@]}" -vf 'setpts=PTS+2*gte(N\,3)' -fps_mode passthrough \
			-c:v "${encoder[@]}" -threads 1 -pix_fmt "$planar" clip.mkv
		probe=$(ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,profile,pix_fmt,width,height,time_base \
			-of default=nw=1 clip.mkv)
		for field in "codec_name=$codec" "pix_fmt=$planar" "width=$width" "height=$height" time_base=1/1000; do
			grep -Fxq "$field" <<< "$probe"
		done
		"${ff[@]}" -hwaccel none -threads 1 -i clip.mkv -pix_fmt "$surface" \
			-fps_mode passthrough -threads 1 -f rawvideo decoded.raw
		# Use the actual Matroska presentation timestamps, including the
		# two-frame gap inserted above. No fixed-rate reconstruction.
		ffprobe -v error -select_streams v:0 -show_entries frame=best_effort_timestamp \
			-of default=nw=1 clip.mkv | sed -n 's/^best_effort_timestamp=//p' > pts.ms
		./check "$surface" source.raw decoded.raw pts.ms "$size" "${output[@]}"
		if [[ -n $player ]]; then
			ffprobe -v error -select_streams a:0 -show_entries frame=best_effort_timestamp,nb_samples \
				-of csv=p=0 clip.mkv | tr ',' ' ' >audio.ms
			"$player" pts.ms audio.ms rgb32.raw
		fi
		if [[ -x ./play ]]; then
			./play "$surface" source.raw decoded.raw
			"${ff[@]}" -hwaccel none -threads 1 -i clip.mkv -pix_fmt "$planar" \
				-fps_mode passthrough -threads 1 -f rawvideo planar.raw
			./play "$planar" source.raw planar.raw
		fi
		printf 'PASS host software %s %s %s %s %s frames=%s\n' "$codec" \
			"$(grep '^profile=' <<< "$probe")" "$planar" "$surface" "$size" "$frames"
	done
done
