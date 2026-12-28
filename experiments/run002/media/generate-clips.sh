#!/bin/bash
# SPDX-License-Identifier: MIT
# Shared fixture loop, sourced in a disposable directory. A consumer must
# be provided explicitly. All profiles use the same encoder and verifier.
declare -F run002_consume_clip >/dev/null || return 1
ffmpeg -version | sed -n 1p
for bits in 8 10; do
	fmt=yuv420p
	if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
	for codec in h264 hevc vp9 av1; do
		case "$codec" in
			h264) if [[ $bits == 10 ]]; then continue; fi
				encoder=(libx264 -profile:v high -bf 2 -x264-params b-adapt=0) ;;
			hevc) encoder=(libx265 -x265-params pools=none:frame-threads=1:log-level=error:bframes=2:b-adapt=0) ;;
			vp9) encoder=(libvpx-vp9 -lag-in-frames 0 -auto-alt-ref 0) ;;
			av1) encoder=(libaom-av1 -cpu-used 8 -lag-in-frames 0 -auto-alt-ref 0) ;;
		esac
		ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
			-i "testsrc2=size=128x80:rate=30,format=$fmt" -frames:v 16 \
			-vf 'setparams=color_primaries=bt709:color_trc=bt709:colorspace=bt709:range=tv,setpts=PTS+2*gte(N\,8)' -fps_mode passthrough -c:v "${encoder[@]}" \
			-threads 1 -pix_fmt "$fmt" -color_range tv -colorspace bt709 \
			-color_primaries bt709 -color_trc bt709 -fflags +bitexact clip.mkv
		run002_consume_clip
		python3 -B "$here/verify-clip.py" clip.mkv "$codec" "$bits"
	done
done
