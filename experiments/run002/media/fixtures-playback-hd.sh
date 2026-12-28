#!/bin/bash
# SPDX-License-Identifier: MIT
# Helper for test-playback-hd.sh. No raw frame files or capture devices.
set -euo pipefail
export LC_ALL=C
out=$(cd "${1:?empty private clip directory}" && pwd -P)
cd "$out"
test -z "$(ls -A)"
ffmpeg -version | sed -n 1p
for track in h264_8 hevc_10 vp9_8 av1_10 hevc_8 vp9_10 av1_8; do
	codec=${track%_*}
	bits=${track#*_}
	fmt=yuv420p
	if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
	case "$codec" in
		h264) enc=(libx264 -preset veryfast -profile:v high -bf 2
			-x264-params b-adapt=0:scenecut=0) ;;
		hevc) enc=(libx265 -preset ultrafast
			-x265-params pools=none:frame-threads=1:log-level=error:bframes=2:b-adapt=0:scenecut=0) ;;
		vp9) enc=(libvpx-vp9 -deadline realtime -cpu-used 8 -lag-in-frames 0 -auto-alt-ref 0) ;;
		av1) enc=(libaom-av1 -usage realtime -cpu-used 8 -lag-in-frames 0) ;;
	esac
	# 240 pictures in 242 clock ticks. Preserve the deliberate two-tick
	# gap. Audio is synchronous mono PCM in the same Matroska container.
	ffmpeg -nostdin -loglevel error -n -filter_threads 1 -filter_complex_threads 1 \
		-f lavfi -i "testsrc2=size=1920x1080:rate=30:duration=8,format=$fmt" \
		-f lavfi -i 'sine=frequency=997:sample_rate=48000:duration=8.066667' \
		-map 0:v:0 -map 1:a:0 -vf 'setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv,setpts=PTS+2*gte(N\,120)' -fps_mode passthrough \
		-c:v "${enc[@]}" -g 30 -b:v 2200k -threads:v 1 -pix_fmt "$fmt" \
		-color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
		-c:a pcm_s16le -threads:a 1 -fflags +bitexact -fs 10M "$track.mkv"
	ffprobe -v error -threads 1 -select_streams v:0 -show_entries packet=pts,flags \
		-of csv=p=0 "$track.mkv" >"$track.csv"
	test "$(wc -l <"$track.csv")" -eq 240
	sha256sum "$track.mkv" "$track.csv"
	ffprobe -v error -threads 1 -select_streams v:0 \
		-show_entries stream=codec_name,profile,pix_fmt,width,height,color_range,color_space,color_transfer,color_primaries,time_base \
		-of compact=p=0 "$track.mkv"
done
du -sb .
