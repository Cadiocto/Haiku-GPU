#!/bin/bash
# SPDX-License-Identifier: MIT
# Single-core Linux playback test. No display, sound device, VA or GPU.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(cd "${1:?pass pinned RenkuOS source export}" && pwd -P)
ff=$(cd "${2:?pass FFmpeg 7.1.6 headers including libswscale}" && pwd -P)
out=$(realpath -m "${3:?pass new evidence directory}")
mkdir "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [[ $# == 4 ]]; then supplied=$(cd "$4" && pwd -P); fi
runner=(nice -n 14 taskset -c "$(python3 -B -c 'import os; print(max(os.sched_getaffinity(0)))')")
cd "$tmp"
decoder=src/add-ons/media/plugins/ffmpeg
player=src/apps/mediaplayer/media_node_framework
mkdir -p "$decoder" "$player/video"
cp "$os/$decoder/"{AVCodecDecoder.h,AVCodecDecoder.cpp,Utilities.h} "$decoder/"
cp "$os/$player/"{NodeManager.cpp,NodeManager.h,PlaybackManager.cpp} "$player/"
cp "$os/$player/video/"{VideoConsumer.h,VideoConsumer.cpp,VideoProducer.cpp} "$player/video/"
test "$(sha256sum "$player/video/VideoConsumer.cpp" | cut -d' ' -f1)" = 146d0df60176613686f7a376b612b15dd4491948cfb6e16f81056e88c6ca466a
bash "$here/stage-decoder.sh" "$tmp"
git apply --whitespace=error-all "$here/present-window.patch"
python3 -B - "$decoder" "$player" >methods.inc <<'PY'
from pathlib import Path
import sys
d,p=map(Path,sys.argv[1:])
decoder=(d/'AVCodecDecoder.cpp').read_text()
consumer=(p/'video/VideoConsumer.cpp').read_text()
util=(d/'Utilities.h').read_text()
start=util.index('struct avpacket_user_data {')
Path('metadata.inc').write_text(util[start:util.index('\n};',start)+3]+'\n')
def cut(text,key):
    start=text.index('\n'+key+'(')
    print(text[text.rindex('\n',0,start)+1:text.index('\n}',start)+2])
print(next(line for line in decoder.splitlines() if line.startswith('static const int kMaxConversionThreads')))
cut(decoder,'dont_free_buffer')
for method in ('_ResetTempPacket', 'SeekedTo', '_LoadNextChunkIfNeededAndAssignStartTime',
               '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame',
               '_HandleNewVideoFrameAndUpdateSystemState', '_UpdateMediaHeaderForVideoFrame',
               '_CreateSwsContext', '_ScaleFrameThreaded',
               '_DeinterlaceAndColorConvertVideoFrame', '_DecodeVideo'):
    cut(decoder,'AVCodecDecoder::'+method)
print(next(line for line in consumer.splitlines() if line.startswith('static const bigtime_t kMaxBufferLateness')))
for method in ('BufferReceived', 'HandleEvent', '_SetPerformanceTimeBase', '_QueueBuffer',
               '_DropBuffer', '_HandleBuffer', '_UnsetTargetBuffer'):
    cut(consumer,'VideoConsumer::'+method)
PY
sha256sum methods.inc metadata.inc >"$out/extracted.sha256"
flags=(-std=c++17 -Wall -Wextra -Werror -Wno-unused-parameter -O3 -I. -I"$decoder" -I"$here" -isystem "$ff")
if [[ ${RUN002_HD_SAN:-0} == 1 ]]; then
	flags+=(-O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie)
fi
"${runner[@]}" "${CXX:-g++}" "${flags[@]}" "$here/../../../tests/run002_playback_hd.cpp" \
	-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libswscale.so.8 \
	-lm -pthread -o playback
if [[ $# == 4 ]]; then
	clips=$supplied
	(cd "$clips" && sha256sum *.mkv *.csv) >"$out/clips.sha256"
else
	mkdir clips
	clips=$tmp/clips
	"${runner[@]}" bash "$here/fixtures-playback-hd.sh" "$clips" | tee "$out/fixtures.log"
fi
"${runner[@]}" ./playback "$clips" "$out/frames.csv" "${RUN002_HD_MODE:-realtime}" \
	2>&1 | tee "$out/control.log"
if [[ ${RUN002_HD_MODE:-realtime} == realtime ]]; then
	python3 -B "$here/check-playback-hd.py" "$out/frames.csv" | tee "$out/summary.log"
fi
