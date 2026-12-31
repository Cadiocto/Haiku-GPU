#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
ulimit -c 0
tests=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$tests/../.." && pwd)
src=$(realpath -e "${1:?RenkuOS with base and direct patches applied}")
sdk=$(realpath -e "${2:?FFmpeg 7.1 SDK}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
python3 -B - "$src" "$work" <<'PY'
from pathlib import Path
import sys
src,work=map(Path,sys.argv[1:])
def method(path,needle):
    s=path.read_text()
    i=s.index(needle)
    return s[i:s.index('\n}\n',i)+2]+'\n'
(work/'decoder-method.inc').write_text(method(src/'src/add-ons/media/plugins/ffmpeg/AVCodecDecoder.cpp','status_t\nAVCodecDecoder::Decode('))
(work/'track-method.inc').write_text(method(src/'src/kits/media/MediaTrack.cpp','status_t\nBMediaTrack::ReadFrames(void* buffer, int64* _frameCount,\n\tmedia_header* _header,'))
s=(src/'src/apps/mediaplayer/media_node_framework/video/VideoProducer.cpp').read_text()
i=s.index('bool wasCached = false;')
(work/'producer-body.inc').write_text(s[i:s.index('// Only if everything went fine',i)])
PY
cp "$src/src/add-ons/media/plugins/ffmpeg/Run002StreamClient.h" "$work/"
cp "$repo/experiments/run002/media/Run002StreamWire.h" "$repo/experiments/run002/media/Run002VideoPump.h" "$repo/experiments/run002/app_server/N150DirectProtocol.h" "$work/"
# Share the new marker with the baseline fixture only; old source cannot emit it.
cp "$repo/experiments/run002/app_server/N150DirectSlot.h" "$work/"
"${CXX:-g++}" -DN150_STAGED_COPY -Wl,--export-dynamic-symbol=n150_player_claim_v2 -std=c++17 \
    -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$work" -I"$repo/tests/run002-stream" -isystem "$sdk" \
    -DN150_TEST_STREAM_PROGRAM="\"$work/client\"" "$tests/producer-error.cpp" \
    -Wl,--wrap=read,--wrap=av_frame_get_buffer -l:libavutil.so.59 -ldl -o "$work/client"
"$work/client" "${@:3}" 2>&1 | tee "$work/replay.log"
if [[ $# == 2 ]]; then
python3 -B - "$work/replay.log" <<'PY2'
from pathlib import Path
import sys,re
s=Path(sys.argv[1]).read_text()
x=re.findall(r"HELD_RELEASE_BEGIN sample=(\d+)\n(.*?)HELD_RELEASE_END sample=\1 reaped=1 destructor_status=UNOBSERVABLE GPU=NOT_RUN",s,re.S)
assert len(x)==5
for sample,body in x:
    assert body.count("close=OK" if sample=="110" else "close=FAIL")==1
print("HELD_RELEASE_LOG=PASS 1 clean + 4 failure outcomes; native receiver not exercised")
PY2
fi
