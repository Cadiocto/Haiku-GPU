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
	test "$(git hash-object "$src/AVCodecDecoder.cpp")" = ba255872c8687fc3ee80a1d6fe21dc180e4560fa
	test "$(git hash-object "$src/AVCodecDecoder.h")" = 9708f0d0fb0c43a0ad9485519829e8c97c6acaec
	test "$(git hash-object "$src/Utilities.h")" = 790f95ead346c7ccaf9d64f41135884d1e2fcba2
else
	for f in AVCodecDecoder.cpp AVCodecDecoder.h Utilities.h; do
		git -C "$os" show "$rev:$src/$f" >"$src/$f"
	done
fi
for patch in cpu-transfer frame-publication vaapi-opt-in video-pump; do
	git apply --whitespace=error-all "$here/$patch.patch"
done
python3 - "$src" >decoder.inc <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
s=(d/'AVCodecDecoder.cpp').read_text()
for method in ('_ResetTempPacket', '_LoadNextChunkIfNeededAndAssignStartTime',
               '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame'):
    at=s.index('\nAVCodecDecoder::'+method+'(')
    print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2])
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
		./streams clip.mkv "$codec" "$bits"
		./transport clip.mkv "$codec" "$bits"
		python3 -B "$here/verify-clip.py" clip.mkv "$codec" "$bits"
	done
done
python3 -B "$here/verify-clip.py" --controls
