#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run with trusted Haiku-GPU sources at 06472b28 and FFmpeg 7.1/libva 2.22 SDKs.
# Uses real userspace FFmpeg with the synthetic transport of tests/run002-stream.
# All modifications are to a temporary copy of the test code.
set -euo pipefail
export LC_ALL=C
repo=$(realpath -e "$1")
sdk=$(realpath -e "$2")
va=$(realpath -e "$3")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
tests="$repo/tests/run002-stream"
here="$repo/experiments/run002/media"
python3 -B - "$tests/ownership.cpp" <<'PY'
import sys
from pathlib import Path
src=Path(sys.argv[1]).read_text()
assert src.count('case Fault::SurfaceWait:')==1
assert src.count('case Fault::CropWait:\n\t\tcase Fault::OfferMutation:')==1
cases={
'height':'input.height -= 2',
'crop_left':'input.crop_left ^= 2',
'crop_top':'input.crop_top ^= 2',
'crop_bottom':'input.crop_bottom ^= 2',
'range':'input.color_range=AVCOL_RANGE_JPEG',
'primaries':'input.color_primaries=AVCOL_PRI_BT2020',
'transfer':'input.color_trc=AVCOL_TRC_BT2020_10',
'chroma':'input.chroma_location=AVCHROMA_LOC_TOP',
'picture_type':'input.pict_type=AV_PICTURE_TYPE_P',
'flags':'input.flags ^= AV_FRAME_FLAG_KEY',
'best_effort_timestamp':'input.best_effort_timestamp=AV_NOPTS_VALUE',
'pts':'input.pts=AV_NOPTS_VALUE',
'duration':'input.duration+=1'}
multi='\n'.join(f'case {i}: {expr}; break;' for i,expr in enumerate(cases.values()))
src=src.replace('case Fault::SurfaceWait:', '''case Fault::CropWait: {
             switch (atoi(getenv("TL149_EXTRA"))) {
''' +multi +'''
              default: assert(false);
             }
             break;
          }
          case Fault::SurfaceWait:''',1).replace('case Fault::CropWait:\n\t\tcase Fault::OfferMutation:', 'case Fault::OfferMutation:')
Path('extra.cpp').write_text(src)
Path('extra.cases').write_text('\n'.join(cases)+'\n')
PY
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32
export N150_STREAM_ASAN=1
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2
    -fsanitize=undefined -fno-sanitize-recover=all -I"$tests/.."
    -isystem "$sdk" -isystem "$va" -I"$here" -I"$here/libva" -I"$here/../render")
if [[ ${N150_STREAM_ASAN:-0} == 1 ]]; then flags+=(-fsanitize=address -fno-omit-frame-pointer); fi
libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 -lm -pthread -ldl)
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" \
    -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
buildWorker() {
    "${CXX:-g++}" -I"$1" "${flags[@]}" -no-pie extra.cpp \
        -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
        -Wl,--wrap=avcodec_receive_frame,--wrap=vaSyncSurface2,--wrap=vaMapBuffer ./renku_iHD_drv_video.so \
        "${libs[@]}" -o "$2"
}
ffmpeg -v error -xerror -nostdin -y -filter_threads 1 -f lavfi -i testsrc2=size=128x80:rate=30 \
    -frames:v 16 -c:v libx264 -preset veryfast -profile:v high -pix_fmt yuv420p -bf 2 -threads 1 \
    -color_range tv -colorspace bt709 -color_trc bt709 -color_primaries bt709 clip.mkv
buildWorker "$here" ownership
i=0
while read -r name; do
    TL149_EXTRA=$i ./ownership clip.mkv 2 >case.log 2>&1 || { cat case.log; exit 1; }
    printf '%s ' "$name"
    grep -x 'FRAME_IDENTITY_CASE case=2 rc=-5 waits=1 offers=0' case.log
    i=$((i+1))
done <extra.cases
test "$i" -eq 13
echo "METADATA_WAIT=PASS cases=$i SYNTHETIC=1 VCS=NOT_RUN"
