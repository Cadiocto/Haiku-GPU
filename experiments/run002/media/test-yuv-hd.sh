#!/bin/bash
# SPDX-License-Identifier: MIT
# Standalone host-only CPU comparison. No physical panel or VCS result.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
tests="$here/../../../tests"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
out=$(realpath -m "${1:?new output directory}")
mkdir "$out"
flags=(-std=c++17 -O3 -Wall -Wextra -Werror -I"$here")
"${CXX:-g++}" "${flags[@]}" "$tests/run002_yuv_blocks.cpp" -o "$tmp/blocks"
"$tmp/blocks" >"$out/blocks.log"
tail -1 "$out/blocks.log"
"${CXX:-g++}" "${flags[@]}" "$tests/run002_yuv_hd.cpp" -o "$tmp/hd"
frames=${FRAMES:-900}
[[ $frames =~ ^[1-9][0-9]{0,4}$ ]]
cd "$tmp"
ff=(ffmpeg -v error -y -nostdin -filter_threads 1 -threads 1)
ffmpeg -version | head -n 1
for surface in nv12 p010le; do
	if [[ $surface == nv12 ]]; then
		fmt=yuv420p
		encoder=(libx264 -preset veryfast -profile:v high -threads 2)
	else
		fmt=yuv420p10le
		encoder=(libx265 -preset ultrafast -x265-params pools=none:frame-threads=2:log-level=error)
	fi
	"${ff[@]}" -f lavfi -i "testsrc2=size=1920x1080:rate=30,format=$fmt" -frames:v "$frames" \
		-c:v "${encoder[@]}" -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 \
		-fflags +bitexact "$surface.mkv"
	sha256sum "$surface.mkv"
	ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,profile,pix_fmt,width,height,avg_frame_rate,time_base,color_space \
		-of default=nw=1 "$surface.mkv"
	ffprobe -v error -threads 1 -select_streams v:0 -show_entries frame=best_effort_timestamp \
		-of default=nw=1 "$surface.mkv" | sed -n 's/^best_effort_timestamp=//p' >pts.ms
	test "$(wc -l <pts.ms)" -eq "$frames"
	"${ff[@]}" -hwaccel none -i "$surface.mkv" -threads 1 -fps_mode passthrough -pix_fmt "$surface" \
		-f rawvideo - | ./hd "$surface" pts.ms >"$out/$surface.csv"
	python3 -B - "$out/$surface.csv" "$frames" <<'PY'
import sys,csv,math
rows=list(csv.DictReader(open(sys.argv[1])))
assert len(rows)==int(sys.argv[2])
for label in ("read_us","scalar_wall_us","simd_wall_us","scalar_cpu_us","simd_cpu_us"):
    data=sorted(int(r[label]) for r in rows)
    print(label, "p50/p95/p99", *(data[math.ceil(q*len(rows))-1] for q in (.5,.95,.99)),
          "sum",sum(data),"over_1_30s",sum(v*30>1000000 for v in data))
print("PASS CPU only, identical 1920x1080 portrait output, frames",len(rows),"physical_display=NOT_RUN VCS=NOT_RUN")
PY
done
