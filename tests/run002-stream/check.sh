#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
testdir=$(cd "$(dirname "$0")" && pwd)
here=$(cd "$testdir/../../experiments/run002/media" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp -r "$host/renku-media" os
bash "$here/stage-decoder.sh" os
src=os/src/add-ons/media/plugins/ffmpeg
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
    n150_stream::Client fRun002Stream;
    const AVCodec *fCodec=nullptr,*fContextCodec=nullptr;
    status_t _OpenVideoCodec();
    status_t _AllocateCodecContext(const AVCodec*) { abort(); }
    void _ApplyEssentialVideoContainerPropertiesToContext() { abort(); }''')
Path('harness.inc').write_text(s)
PY
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I. -I"$src" -I"$testdir/.."
    -isystem "$host/ff-sdk" -isystem "$host/libva" -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_STREAM_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" -no-pie -DN150_TEST_STREAM_PROGRAM="\"$work/player\"" \
    "$testdir/client.cpp" "$here/../integration/NativeVaWorker.cpp" \
    -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create,--wrap=waitpid ./renku_iHD_drv_video.so \
    -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 -o player
run002_consume_clip() {
    ./player clip.mkv "$codec" "$bits"
}
source "$here/generate-clips.sh"
