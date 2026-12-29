#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
testdir=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$testdir/../../experiments/run002/media" && pwd)
src=os/src/add-ons/media/plugins/ffmpeg
if [[ ${1:-} == --private-ffmpeg6 ]]; then
    os=$(realpath -e "${2:?pinned RenkuOS tree}")
    va=$(realpath -e "${3:?staged Renku libva}")
    private=$(realpath -e "${4:?test-va-playback.sh build directory}")
    rev=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
    [[ $(git -C "$os" rev-parse HEAD) == "$rev" ]]
    sdk=$private/build
    grep -Fx '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
    grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+60$' "$sdk/libavcodec/version_major.h"
    for codec in H264 HEVC VP9 AV1; do
        grep -Fx "#define CONFIG_${codec}_VAAPI_HWACCEL 1" "$sdk/config_components.h"
    done
    libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
          "$private/libva.so.2" -Wl,-rpath,"$private")
else
    host=$(realpath -e "${1:?TL18 kit/reference/host}")
    sdk=$host/ff-sdk
    va=$host/libva
    libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
    if [[ ${2:-} == --headers-ffmpeg6 ]]; then
        sdk=$(realpath -e "${3:?FFmpeg 6.1.5 headers with generated avconfig.h for x86_64}")
        while read -r sha name; do
            [[ $(git hash-object "$sdk/$name") == "$sha" ]]
        done <"$testdir/ff6-headers.git"
        grep -Fx '#define AV_HAVE_BIGENDIAN 0' "$sdk/libavutil/avconfig.h"
        grep -Fx '#define AV_HAVE_FAST_UNALIGNED 1' "$sdk/libavutil/avconfig.h"
    fi
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p "$src"
for f in AVCodecDecoder.cpp AVCodecDecoder.h Utilities.h Jamfile; do
    if [[ $1 == --private-ffmpeg6 ]]; then
        git -C "$os" show "$rev:${src#os/}/$f" >"$src/$f"
    else
        cp "$host/renku-media/${src#os/}/$f" "$src/$f"
    fi
done
bash "$here/stage-decoder.sh" os
grep -Eq '^[[:space:]]*network$' "$src/Jamfile"
python3 - "$src" "$testdir/../run002_va_streams.cpp" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
s=(d/'AVCodecDecoder.cpp').read_text()
with open('decoder.inc','w') as stream:
    for m in ('_ResetTempPacket', '_LoadNextChunkIfNeededAndAssignStartTime',
              '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame','_OpenVideoCodec'):
        at=s.index('\nAVCodecDecoder::'+m+'(')
        print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2],file=stream)
u=(d/'Utilities.h').read_text()
start=u.index('struct avpacket_user_data {')
Path('metadata.inc').write_text(u[start:u.index('\n};',start)+3]+'\n')
u=Path(sys.argv[2]).read_text()
s=u[u.index('#include "metadata.inc"'):u.index('static void packetCases()')]
s=s.replace('struct AVCodecDecoder {','''struct AVCodecDecoder {
    enum { B_CODEC_TYPE_INFO=11 };
    struct Format { unsigned user_data_type=B_CODEC_TYPE_INFO;
        unsigned char user_data[48]{};
    } fInputFormat;
    n150_stream::Client fRun002Stream;
    const AVCodec *fCodec=nullptr,*fContextCodec=nullptr;
    status_t _OpenVideoCodec();
    status_t _AllocateCodecContext(const AVCodec*) { abort(); }
    void _ApplyEssentialVideoContainerPropertiesToContext() { abort(); }''')
Path('harness.inc').write_text(s)
PY
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I. -I"$src" -I"$testdir/.."
    -isystem "$sdk" -isystem "$va" -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_STREAM_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
if [[ ${2:-} == --headers-ffmpeg6 ]]; then
    # Compile only. Never link the FFmpeg 6 ABI to the FFmpeg 7 host runtime.
    for unit in "$testdir/reply.cpp" "$testdir/client.cpp" "$here/../integration/NativeVaWorker.cpp" "$testdir/../run002_avc_idr.cpp"; do
        "${CXX:-g++}" "${flags[@]}" -DN150_TEST_STREAM_PROGRAM="\"$work/player\"" \
            -c "$unit" -o "${unit##*/}.o"
        echo "PASS Linux FFmpeg 6.1.5 VA 1.22 ${unit##*/} compile_only=1 VCS=NOT_RUN"
    done
    exit 0
fi
# Use matching headers and libraries for both the private 6.1 and host
# 7.1 runs. The header-only path above never starts a subprocess.
"${CXX:-g++}" "${flags[@]}" -no-pie -DN150_TEST_STREAM_PROGRAM="\"$work/reply\"" \
    "$testdir/reply.cpp" -Wl,--wrap=read,--wrap=av_frame_get_buffer \
    "${libs[@]}" -lm -pthread -ldl -o reply
./reply
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -no-pie -DN150_TEST_STREAM_PROGRAM="\"$work/player\"" \
    "$testdir/client.cpp" "$here/../integration/NativeVaWorker.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create,--wrap=waitpid ./renku_iHD_drv_video.so \
    "${libs[@]}" -lm -pthread -ldl -o player
run002_consume_clip() {
    ./player clip.mkv "$codec" "$bits"
}
source "$here/generate-clips.sh"
