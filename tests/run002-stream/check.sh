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
# Exercise the same reader and MediaPlayer staging as the live image. The
# standalone header-only export can omit the Renku checkout.
player=src/apps/mediaplayer/media_node_framework
if [[ $1 == --private-ffmpeg6 ]]; then
    git -C "$os" archive "$rev" "$player" "${src#os/}/AVFormatReader.cpp" | tar -xf - -C os
elif [[ -f "$host/../iris/renku/${src#os/}/AVFormatReader.cpp" ]]; then
    cp "$host/../iris/renku/${src#os/}/AVFormatReader.cpp" "$src/"
    mkdir -p "os/$(dirname "$player")"
    cp -R "$host/renku-media/$player" "os/$player"
fi
if [[ -f "$src/AVFormatReader.cpp" ]]; then
    bash "$here/../boot/stage-live-media.sh" os >live.log
    (cd os && sha256sum --quiet -c <(grep '^[a-f0-9]\{64\} ' ../live.log))
    sha256sum "$src"/{AVCodecDecoder.cpp,AVFormatReader.cpp,Jamfile}
else
    bash "$here/stage-decoder.sh" os
fi
grep -Eq '^[[:space:]]*network$' "$src/Jamfile"
python3 - "$src" "$testdir/../run002_va_streams.cpp" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
s=(d/'AVCodecDecoder.cpp').read_text()
with open('decoder.inc','w') as stream:
    for m in ('_ResetTempPacket', '_LoadNextChunkIfNeededAndAssignStartTime',
              '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame','_OpenVideoCodec',
              'SeekedTo','NegotiateOutputFormat','Decode'):
        at=s.index('\nAVCodecDecoder::'+m+'(')
        print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2],file=stream)
u=(d/'Utilities.h').read_text()
start=u.index('struct avpacket_user_data {')
Path('metadata.inc').write_text(u[start:u.index('\n};',start)+3]+'\n')
u=Path(sys.argv[2]).read_text()
s=u[u.index('#include "metadata.inc"'):u.index('static void packetCases()')]
if (d/'AVFormatReader.cpp').exists():
    reader=(d/'AVFormatReader.cpp').read_text()
    with open('reader.inc','w') as stream:
        for m in ('_ConvertFromStreamTimeBase','GetNextChunk'):
            at=reader.index('\nStreamBase::'+m+'(')
            print(reader[reader.rindex('\n',0,at)+1:reader.index('\n}',at)+2],file=stream)
    s=s[:s.index('struct media_header {')]+'#define RUN002_LIVE_READER 1\n#include "reader.h"\n'+s[s.index('struct AVCodecDecoder {'):]
    s=s[:s.index('\t\tav_packet_rescale_ts(source,')]+"""
        StreamBase reader{*source,input->streams[0]};
        return reader.GetNextChunk(bytes,n,header);
"""+s[s.index('\n\t}\n\t~AVCodecDecoder()'):]
s=s.replace('struct AVCodecDecoder {','''struct AVCodecDecoder {
    enum { B_CODEC_TYPE_INFO=11 };
    struct Format { unsigned user_data_type=B_CODEC_TYPE_INFO;
        unsigned char user_data[48]{};
    } fInputFormat;
    n150_stream::Client fRun002Stream;
    const AVCodec *fCodec=nullptr,*fContextCodec=nullptr;
    status_t _OpenVideoCodec();
    bool fCodecInitDone=false,fIsAudio=false;
    int64 fFrame=0;
    int fDecodedDataBufferOffset=0,fDecodedDataBufferSize=0,fDecodedDataSizeInBytes=0;
    AVFrame* fFilterFrame=nullptr;
    FakeGraph* fFilterGraph=nullptr;
    status_t SeekedTo(int64,bigtime_t);
    status_t Decode(void*,int64*,media_header*,media_decode_info*);
    status_t NegotiateOutputFormat(media_format*);
    status_t _DecodeVideo(void*,int64*,media_header*,media_decode_info*) { abort(); }
    status_t _DecodeAudio(void*,int64*,media_header*,media_decode_info*) { abort(); }
    const AVCodec* _VideoCodec() { return fCodec; }
    status_t _AllocateCodecContext(const AVCodec*) { return B_OK; }
    status_t _NegotiateVideoOutputFormat(media_format* fmt) { return fmt->prime; }
    status_t _NegotiateAudioOutputFormat(media_format*) { abort(); }
    void _ApplyEssentialVideoContainerPropertiesToContext() { abort(); }''')
Path('harness.inc').write_text(s)
PY
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I. -I"$src" -I"$testdir/.." -I"$testdir/../run002-tl18-desktop"
    -isystem "$sdk" -isystem "$va" -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_STREAM_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
if [[ ${2:-} == --headers-ffmpeg6 ]]; then
    # Compile only. Never link the FFmpeg 6 ABI to the FFmpeg 7 host runtime.
    for unit in "$testdir/reply.cpp" "$testdir/client.cpp" "$testdir/ownership.cpp" "$testdir/tiles.cpp" "$here/../integration/NativeVaWorker.cpp" "$testdir/../run002_avc_idr.cpp"; do
        "${CXX:-g++}" "${flags[@]}" -DN150_TEST_STREAM_PROGRAM="\"$work/player\"" \
            -c "$unit" -o "${unit##*/}.o"
        echo "PASS Linux FFmpeg 6.1.5 VA 1.22 ${unit##*/} compile_only=1 VCS=NOT_RUN"
    done
    exit 0
fi
# The v1 copyback must preserve the exact visible chroma-aligned crop.
if [[ $1 == --private-ffmpeg6 ]]; then
    N150_DIRECT_FFMPEG6="$private" bash "$testdir/check-visible-crop.sh" "$sdk"
else
    bash "$testdir/check-visible-crop.sh" "$sdk"
fi
# Use matching headers and libraries for both the private 6.1 and host
# 7.1 runs. The header-only path above never starts a subprocess.
"${CXX:-g++}" "${flags[@]}" -no-pie -DN150_TEST_STREAM_PROGRAM="\"$work/reply\"" \
    "$testdir/reply.cpp" -Wl,--wrap=read,--wrap=av_frame_get_buffer \
    "${libs[@]}" -lm -pthread -ldl -o reply
./reply
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
source "$testdir/tiles.sh"
"${CXX:-g++}" "${flags[@]}" -no-pie -DN150_TEST_STREAM_PROGRAM="\"$work/player\"" \
    "$testdir/client.cpp" "$here/../integration/NativeVaWorker.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create,--wrap=waitpid ./renku_iHD_drv_video.so \
    "${libs[@]}" -lm -pthread -ldl -o player
"${CXX:-g++}" "${flags[@]}" -no-pie "$testdir/ownership.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
    -Wl,--wrap=avcodec_receive_frame,--wrap=vaSyncSurface2,--wrap=vaMapBuffer ./renku_iHD_drv_video.so \
    "${libs[@]}" -lm -pthread -ldl -o ownership
run002_consume_clip() {
    if [[ $codec == h264 ]]; then ./ownership clip.mkv; fi
    ./player clip.mkv "$codec" "$bits"
}
source "$here/generate-clips.sh"
