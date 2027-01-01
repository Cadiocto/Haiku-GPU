#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
tests=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$tests/../../experiments/run002/media" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
source_root=
if [[ -n ${2:-} ]]; then source_root=$(realpath -e "$2"); fi
sdk=$host/ff-sdk
version=7
private=
va=$host/libva
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -ldl)
va_lib=(-l:libva.so.2)
if [[ -n ${N150_DIRECT_FFMPEG6:-} ]]; then
    # Private host build with PIC archives, MOV for fractional PTS, and
    # the same VA and codec patches as the native worker.
    private=$(realpath -e "$N150_DIRECT_FFMPEG6")
    sdk=$private/build
    version=6.1.5
    va=$(realpath -e "${N150_DIRECT_VA:?pass staged libva 2.22.0}")
    grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+60$' "$sdk/libavcodec/version_major.h"
    grep -Fxq '6.1.5' "$sdk/RELEASE"
    grep -Fxq '#define CONFIG_MOV_DEMUXER 1' "$sdk/config_components.h"
    grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
    if ! grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
        echo "CPU AV1 recovery requires --enable-libdav1d --enable-decoder=libdav1d" >&2
        exit 1
    fi
    dav1d=$(PKG_CONFIG_PATH="$private:${PKG_CONFIG_PATH:-}" pkg-config --libs dav1d)
    read -r -a davlibs <<<"$dav1d"
    va_lib=("$private/libva.so.2" -Wl,-rpath,"$private" -Wl,--exclude-libs,libavcodec.a:libavformat.a:libavutil.a)
    libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
          "${va_lib[@]}" "${davlibs[@]}" -ldl -lm -pthread)
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp -r "$host/renku-media" os
cp "$host/os-parts/src/apps/mediaplayer/Jamfile" os/src/apps/mediaplayer/
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
for rel in src/add-ons/media/plugins/ffmpeg/AVFormatReader.cpp \
    src/apps/mediaplayer/supplier/{ProxyVideoSupplier,MediaTrackVideoSupplier}.cpp; do
    mkdir -p "os/$(dirname "$rel")"
    if [[ -n $source_root ]]; then
        cp "$source_root/$rel" "os/$rel"
    else
        curl -fsSL "https://raw.githubusercontent.com/RenkuOS/Source/$pin/$rel" -o "os/$rel"
    fi
done
bash "$here/../boot/stage-live-media.sh" os > base.log
python3 -B "$here/../boot/media/stage-direct-video.py" os
if python3 -B "$here/../boot/media/stage-direct-video.py" os 2> repeat.log; then exit 1; fi
grep -q 'unexpected staged blob' repeat.log
if [[ ( ${N150_TEST_WINDOW:-0} != 0 || ${N150_TEST_RENKU_IP:-0} != 0 || ${N150_TEST_RENKU_HCP:-0} != 0 ) && -n "$source_root" && -f "$source_root/headers/os/interface/View.h" ]]; then
    bash "$tests/check-window-headers.sh" "$source_root" os "$sdk" "$va" "$host/khronos"
fi
src=os/src/add-ons/media/plugins/ffmpeg
N150_DIRECT_FFMPEG6="$private" bash "$tests/../run002-stream/check-reply.sh" "$host" "$src"
player=os/src/apps/mediaplayer/media_node_framework/video
python3 - "$src" "$tests/../run002_va_streams.cpp" "$player" <<'PY'
from pathlib import Path
import sys
d=Path(sys.argv[1])
s=(d/'AVCodecDecoder.cpp').read_text()
with open('decoder.inc','w') as stream:
    for m in ('_ResetTempPacket', '_LoadNextChunkIfNeededAndAssignStartTime',
              '_CopyChunkToChunkBufferAndAddPadding', '_DecodeNextVideoFrame','_OpenVideoCodec',
              '_HandleNewVideoFrameAndUpdateSystemState', '_DecodeVideo'):
        at=s.index('\nAVCodecDecoder::'+m+'(')
        print(s[s.rindex('\n',0,at)+1:s.index('\n}',at)+2],file=stream)
u=(d/'Utilities.h').read_text()
start=u.index('struct avpacket_user_data {')
Path('metadata.inc').write_text(u[start:u.index('\n};',start)+3]+'\n')
u=Path(sys.argv[2]).read_text()
s=u[u.index('#include "metadata.inc"'):u.index('static void packetCases()')]
reader=(d/'AVFormatReader.cpp').read_text()
with open('reader.inc','w') as stream:
    for m in ('_ConvertFromStreamTimeBase','GetNextChunk'):
        at=reader.index('\nStreamBase::'+m+'(')
        print(reader[reader.rindex('\n',0,at)+1:reader.index('\n}',at)+2],file=stream)
s=s[:s.index('struct media_header {')]+'#include "reader.h"\n'+s[s.index('struct AVCodecDecoder {'):]
# A Media Kit track receives packets only for the selected stream.
s=s.replace('const int r=av_read_frame(input,source);', """
        int r;
        while ((r=av_read_frame(input,source))==0 && source->stream_index==1)
            av_packet_unref(source);
""")
s=s[:s.index('\t\tav_packet_rescale_ts(source,')]+"""
        StreamBase reader{*source,input->streams[0]};
        return reader.GetNextChunk(bytes,n,header);
"""+s[s.index('\n\t}\n\t~AVCodecDecoder()'):]
s=s.replace('status_t _HandleNewVideoFrameAndUpdateSystemState() { return B_OK; }','''
    enum { B_MEDIA_ENCODED_VIDEO=23,B_CODEC_TYPE_INFO=11 };
    struct Format { unsigned user_data_type=B_CODEC_TYPE_INFO;
        unsigned type=B_MEDIA_ENCODED_VIDEO;
        unsigned char user_data[48]{};
    } fInputFormat;
    n150_stream::Client fRun002Stream;
    const AVCodec *fCodec=nullptr,*fContextCodec=nullptr;
    status_t _OpenVideoCodec();
    status_t _HandleNewVideoFrameAndUpdateSystemState();
    status_t _DecodeVideo(void*,int64_t*,media_header*,media_decode_info*);
    status_t _AllocateCodecContext(const AVCodec*) { abort(); }
    void _ApplyEssentialVideoContainerPropertiesToContext() { abort(); }
    int fOutputWidth=0,fOutputHeight=0,fFrame=0;
    media_header fHeader{};
    AVPixelFormat fRun002InputPixelFormat=AV_PIX_FMT_NONE;
    int fDecodedDataSizeInBytes=0;
    uint8_t* fConvertTarget=nullptr;
    uint8_t* fDecodedData=nullptr;
    bool fConvertedToTarget=false;
    void _UpdateMediaHeaderForVideoFrame() {
        fHeader.start_time=fRawDecodedPicture->best_effort_timestamp;
        fHeader.size_used=fOutputWidth*fOutputHeight*4;
    }
    status_t _DeinterlaceAndColorConvertVideoFrame() {
        assert(!fRun002Stream.pending() && fRawDecodedPicture->data[0]);
        return B_OK;
    }''')
Path('harness.inc').write_text(s)
s=(Path(sys.argv[3])/'VideoProducer.cpp').read_text()
drop=s.index('!forceSendingBuffer\n',s.index('if (ignoreEvent || !fRunning'))
Path('drop.inc').write_text(s[drop:s.index(') {',drop)]+'\n')
# The lifetime of the last successful claim spans the producer loop.
start=s.index('VideoProducer::_FrameGeneratorThread()')
assert s.index('bool previousDirect = false;', start)<s.index('while (running)',start)
at=s.index('bool wasCached = false;')
Path('producer.inc').write_text(s[at:s.index('// Only if everything went fine',at)])
with open('supplier.inc','w') as stream:
    for name,method in [('MediaTrackVideoSupplier','ReadFrame'),
                        ('MediaTrackVideoSupplier','SeekToFrame'),('ProxyVideoSupplier','FillBuffer')]:
        u=(Path(sys.argv[3]).parents[1]/'supplier'/(name+'.cpp')).read_text()
        start=u.index('status_t\n'+name+'::'+method+'(')
        print(u[start:u.index('\n}\n\n',start)+2],file=stream)
u=(d/'AVFormatReader.cpp').read_text()
start=u.index('const char* privateVa = getenv("RENKU_N150_PRIVATE_VA");')
Path('colors.inc').write_text('constexpr auto B_MEDIA_ENCODED_VIDEO=AVCodecDecoder::B_MEDIA_ENCODED_VIDEO;\n'+u[start:u.index('\n\t}',start)])
PY
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -I. -I"$tests/.."
    -isystem "$sdk" -isystem "$va" -isystem "$host/khronos")
if [[ ${N150_TEST_VLD_MINUTE:-0} == only ]]; then
    flags+=(-DN150_TEST_VLD_MINUTE=1 -I"$here/..")
fi
if [[ ${N150_TIMELINE_O2:-0} == 1 ]]; then
    [[ ${N150_TEST_TIMELINE:-0} == only && ${N150_GL_ASAN:-0} == 0 ]] || {
        echo "Timing without sanitizer instrumentation requires the isolated timeline test" >&2
        exit 2
    }
else
    flags+=(-fsanitize=undefined -fno-sanitize-recover=all)
    if [[ ${N150_GL_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared -Wno-unused-parameter -I"$tests" -I"$src" \
    -DN150_TEST_STREAM_PROGRAM="\"$work/worker\"" "$tests/direct-plugin.cpp" "${libs[@]}" -Wl,--wrap=fopen -o plugin.so
for executable in player unexported; do
    export_arg=()
    if [[ $executable == player ]]; then export_arg=(-Wl,--export-dynamic-symbol=n150_player_claim_v2 -Wl,--export-dynamic-symbol=n150_player_copy_v1); fi
    "${CXX:-g++}" "${flags[@]}" -no-pie -I"$player" "$tests/direct-player.cpp" \
        "${export_arg[@]}" ./plugin.so -o "$executable"
done
./player --producer-failure
flags+=(-idirafter "$tests/../run002-mock" -I"$here/../app_server" -I"$here/../rcs"
    -I"$here" -I"$here/libva" -I"$here/../render")
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -no-pie "$tests/direct-worker.cpp" \
    "$here/../app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create,--wrap=nanosleep \
    -Wl,--wrap=avcodec_get_hw_frames_parameters ./renku_iHD_drv_video.so \
    "${libs[@]}" "${va_lib[@]}" -o worker
if [[ ${N150_TEST_VLD_MINUTE:-0} == only ]]; then
    source "$tests/check-vld-minute.inc"
    exit 0
fi
if [[ ${N150_TEST_VA_TRANSFER:-0} == 1 ]]; then ./worker --transfer-faults; fi
# Known unsupported High 10 must select software before launching VA.
# Run with no player export and no worker settings. Compare all planes.
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
    -frames:v 16 -c:v libx264 -profile:v high10 -pix_fmt yuv420p10le -threads 1 cpu-high10.mkv
ffmpeg -v error -xerror -nostdin -y -threads 1 -i cpu-high10.mkv -pix_fmt yuv420p10le \
    -threads 1 -f rawvideo cpu-ref.yuv
./unexported --cpu cpu-high10.mkv cpu-ref.yuv 2>cpu.log
[[ $(grep -c '^N150_MEDIAKIT source=cpu reason=unsupported-format codec=h264$' cpu.log) == 3 ]]
if [[ ${N150_TEST_RENKU_IP:-0} != 0 || ${N150_TEST_RENKU_HCP:-0} != 0 || ${N150_TEST_COPY:-0} != 0 ]]; then
    python3 -B "$here/../research/tl18-coordination/video-139/prepare.py" corpus
    for name in h264-ip hevc-main hevc-main10 vp9-8 vp9-10; do
        codec=hevc
        bits=8
        if [[ $name == h264-ip ]]; then codec=h264; fi
        if [[ $name == vp9-* ]]; then codec=vp9; fi
        if [[ $name == *10 ]]; then bits=10; fi
        N150_TEST_COPY_CLIP=1 N150_WINDOW=1 ./unexported "corpus/$name.mkv" "$codec" "$bits"
    done
    for bits in 8 10; do
        cp "corpus/vp9-$bits.mkv" appended.mkv
        printf x >>appended.mkv
        N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_COPY_NEGATIVE=1 ./unexported appended.mkv vp9 "$bits"
        touch copy-depth
        N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_COPY_DEPTH=1 \
            ./unexported "corpus/vp9-$bits.mkv" vp9 "$bits" 2>depth.log
        grep -Fxq 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=vp9' depth.log
        grep -Fxq 'VP9_DEPTH_REJECT bind=0 submit=0' depth.log
        rm copy-depth
    done
    N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_OBSERVE=1 ./player corpus/h264-ip.mkv h264 8
    cp corpus/h264-ip.mkv appended.mkv
    printf x >>appended.mkv
    N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_COPY_NEGATIVE=1 ./unexported appended.mkv h264 8
    N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_COPY_NEGATIVE=1 N150_TEST_STREAMING=1 \
        ./unexported corpus/h264-ip.mkv h264 8
    for fault in copy-lost copy-short; do
        touch "$fault"
        N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_LOST=1 ./unexported corpus/h264-ip.mkv h264 8 2>"$fault.log"
        if [[ $fault == copy-lost ]]; then
            grep -q '^N150_VLD_FAILURE stage=SUBMIT reason=ioctl ' "$fault.log"
        else
            grep -q '^N150_VLD_FAILURE stage=READ reason=reply ' "$fault.log"
        fi
        for bits in 8 10; do
            N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_LOST=1 \
                ./unexported "corpus/vp9-$bits.mkv" vp9 "$bits" >vp9-fault.log 2>&1
            grep -Fxq 'IP_SUBMIT_FAILURE CPU_REPLAY=0' vp9-fault.log
            grep -Fxq 'VP9_LOSS VA=discarded FD=retained submit=1' vp9-fault.log
            echo "PASS VP9 $bits-bit $fault, VA context and surfaces released, fd retains retirement, no CPU replay, VCS=NOT_RUN"
        done
        rm "$fault"
    done
    for fault in copy-layout copy-map copy-unmap; do
        touch "$fault"
        N150_TEST_COPY_CLIP=1 N150_WINDOW=1 N150_TEST_LOST=1 \
            ./unexported corpus/h264-ip.mkv h264 8 >"$fault.log" 2>&1
        grep -Fxq 'IP_SUBMIT_FAILURE CPU_REPLAY=0' "$fault.log"
        grep -Fq 'COPY_FAULT no_reuse=1 released=' "$fault.log"
        echo "PASS $fault, incomplete image withheld, VCS=NOT_RUN"
        rm "$fault"
    done
    if [[ ${N150_TEST_COPY_HD:-0} == 1 ]]; then source "$tests/check-copy-hd.inc"; fi
    if [[ ${N150_TEST_COPY:-0} == only ]]; then exit 0; fi
fi
if [[ ${N150_TEST_RENKU_IP:-0} != 0 ]]; then
    source "$tests/check-renku-ip.inc"
    if [[ $N150_TEST_RENKU_IP == only ]]; then exit 0; fi
fi
if [[ ${N150_TEST_RENKU_HCP:-0} != 0 ]]; then
    source "$tests/check-renku-hcp.inc"
    if [[ $N150_TEST_RENKU_HCP == only ]]; then exit 0; fi
fi
if [[ ${N150_TEST_TIMELINE:-0} != 0 ]]; then
    source "$tests/check-timeline.inc"
    if [[ $N150_TEST_TIMELINE == only ]]; then exit 0; fi
fi
if [[ ${N150_TEST_WINDOW:-0} != 0 ]]; then
    source "$tests/check-window.inc"
    if [[ $N150_TEST_WINDOW == only ]]; then exit 0; fi
fi
run_player() {
    ./player "$1" "$codec" "$bits"
    if [[ ${N150_TEST_VA_TRANSFER:-0} == 1 ]]; then
        touch transfer
        ./player "$1" "$codec" "$bits"
        rm transfer
    fi
}
run002_consume_clip() {
    if [[ $codec == h264 ]]; then UNEXPORTED=1 ./unexported clip.mkv "$codec" "$bits"; fi
    run_player clip.mkv
    if [[ $bits == 8 ]]; then
        ffmpeg -v error -xerror -nostdin -y -i clip.mkv -c:v copy -video_track_timescale 90000 \
            -bsf:v 'setts=pts=round(PTS*30/1000)*3003:dts=round(DTS*30/1000)*3003:duration=3003:time_base=1/90000' timed.mp4
        N150_FRACTIONAL=1 run_player timed.mp4
    fi
}
source "$here/generate-clips.sh"
echo "PASS direct 7 profiles, transfer=${N150_TEST_VA_TRANSFER:-0}, FFmpeg=$version, VCS=NOT_RUN"
