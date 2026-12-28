#!/bin/bash
# SPDX-License-Identifier: MIT
# Helper for test-va-playback.sh. Compile the actual patched packet and pull
# methods in a Linux harness with a Matroska chunk source and synthetic VA.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass pinned RenkuOS source}" && pwd)
va=$(cd "${2:?pass staged libva}" && pwd)
src=src/add-ons/media/plugins/ffmpeg
rev=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
if [[ ${3:-} == --host-ffmpeg7 ]]; then
	# Additional Linux compatibility run. No native driver or transport.
	sdk=$(cd "${4:?pass FFmpeg 7.1.6 headers}" && pwd)
	libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
else
	work=$(cd "${3:?pass private build directory}" && pwd)
	test "$(git -C "$os" rev-parse HEAD)" = "$rev"
	sdk=$work/build
	libs=("$work"/build/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
		"$work/libva.so.2" -Wl,-rpath,"$work")
fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
mkdir -p "$src"
if [[ $3 == --host-ffmpeg7 ]]; then
	# An export of the three exact upstream blobs is sufficient here.
	cp "$os/$src/"{AVCodecDecoder.cpp,AVCodecDecoder.h,Utilities.h} "$src/"
else
	for f in AVCodecDecoder.cpp AVCodecDecoder.h Utilities.h; do
		git -C "$os" show "$rev:$src/$f" >"$src/$f"
	done
fi
bash "$here/stage-decoder.sh" "$scratch"
python3 - "$src" >decoder.inc <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
s=(d/'AVCodecDecoder.cpp').read_text()
for method in ('_ResetTempPacket', '_LoadNextChunkIfNeededAndAssignStartTime',
               '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame'):
    at=s.index('\nAVCodecDecoder::'+method+'(')
    print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2])
with open('conversion.inc','w') as stream:
    for method in ('_DeinterlaceAndColorConvertVideoFrame', '_DecodeVideo'):
        at=s.index('\nAVCodecDecoder::'+method+'(')
        print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2],file=stream)
u=(d/'Utilities.h').read_text()
with open('metadata.inc','w') as stream:
    start=u.index('struct avpacket_user_data {')
    print(u[start:u.index('\n};',start)+3],file=stream)
PY
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined
	-fno-sanitize-recover=all -I. -isystem "$sdk" -isystem "$va")
if [[ $3 == --host-ffmpeg7 ]]; then
	"${CXX:-g++}" "${flags[@]}" "$here/../../../tests/run002_va_playback.cpp" \
		"${libs[@]}" -lm -pthread -ldl -o playback
	./playback
else
	for codec in H264 HEVC VP9 AV1; do
		grep -Fx "#define CONFIG_${codec}_VAAPI_HWACCEL 1" "$sdk/config_components.h"
	done
fi
"${CXX:-g++}" "${flags[@]}" \
	"$here/../../../tests/run002_va_streams.cpp" "$here/../integration/NativeVaWorker.cpp" \
	"${libs[@]}" -lm -pthread -ldl -o streams
./streams
# Compile a test-only DSO. Only its ioctl symbol resolves to the model.
"${CXX:-g++}" "${flags[@]}" -fPIC -shared -fno-exceptions -fno-rtti \
	-I"$here/../render" "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -DRUN002_VLD_TRANSPORT -I"$here/libva" -I"$here/../render" \
	"$here/../../../tests/run002_va_streams.cpp" "$here/../integration/NativeVaWorker.cpp" \
	-Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so "${libs[@]}" -lm -pthread -ldl -o transport
./transport
direct=()
if [[ $3 == --host-ffmpeg7 ]]; then direct=(-DRUN002_HOST_DECODE); fi
"${CXX:-g++}" "${flags[@]}" "${direct[@]}" -I"$src" -Wno-unused-parameter "$here/../../../tests/run002_video_convert.cpp" \
	"${libs[@]}" -lm -pthread -ldl -o convert
./convert
mode=$3
run002_consume_clip() {
	./streams clip.mkv "$codec" "$bits"
	./transport clip.mkv "$codec" "$bits"
	if [[ $mode == --host-ffmpeg7 ]]; then ./convert --direct clip.mkv "$bits"; fi
	ffmpeg -nostdin -loglevel error -hwaccel none -threads 1 -i clip.mkv -fps_mode passthrough \
		-pix_fmt "$fmt" -threads 1 -f rawvideo - | ./convert "$codec" "$bits"
}
source "$here/generate-clips.sh"
python3 -B "$here/verify-clip.py" --controls
