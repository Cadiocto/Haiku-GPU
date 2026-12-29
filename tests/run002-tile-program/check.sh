#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:quarantine_size_mb=32}
tests=$(cd "$(dirname "$0")" && pwd)
testdir=$(cd "$tests/../run002-stream" && pwd)
here=$(cd "$tests/../../experiments/run002/media" && pwd)
N150_INTEL_TILES=$(realpath -e "${N150_INTEL_TILES:?Intel media-driver Gen12 vdbox}")
N150_MESA_TABLES=$(realpath -e "${N150_MESA_TABLES:?pinned Mesa ANV directory}")
if [[ -n ${N150_TILE_OWNER_REFERENCE:-} ]]; then
    N150_TILE_OWNER_REFERENCE=$(realpath -e "$N150_TILE_OWNER_REFERENCE")
fi
unset N150_TILE_FILE
if [[ ${N150_TILE_READBACK:-0} != 0 && -z ${N150_TILE_OWNER_REFERENCE:-} ]]; then
    echo "Tile readback requires N150_TILE_OWNER_REFERENCE" >&2
    exit 2
fi
if [[ ${N150_TILE_READBACK:-0} == loader && $1 != --private-ffmpeg6 ]]; then
    echo "Tile loader requires the private FFmpeg 6.1.5 build" >&2
    exit 2
fi
width=640
height=384
case ${N150_TILE_FULL:-0} in
    1) width=1920; height=1088;;
    1080) width=1920; height=1080;;
esac
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
if [[ $1 == --private-ffmpeg6 ]]; then
    va=$(realpath -e "$2")
    private=$(realpath -e "$3")
    sdk=$private/build
    grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+60$' "$sdk/libavcodec/version_major.h"
    libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a)
    if [[ ${N150_TILE_READBACK:-0} == loader ]]; then
        libs+=(./libva.so.2 -Wl,-rpath,"$work")
    else
        libs+=("$private/libva.so.2" -Wl,-rpath,"$private")
    fi
    if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
        libs+=(-L"$private" -ldav1d)
    fi
else
    host=$(realpath -e "$1")
    sdk=$host/ff-sdk
    va=$host/libva
    grep -Eq '^#define LIBAVCODEC_VERSION_MAJOR[[:space:]]+61$' "$sdk/libavcodec/version_major.h"
    libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
fi
cd "$work"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -O2 -I. -I"$tests" -I"$tests/.."
    -isystem "$sdk" -isystem "$va" -I"$here" -I"$here/libva" -I"$here/../render" -I"$testdir")
"${CXX:-g++}" "${flags[@]}" -ffreestanding -mno-red-zone -Wframe-larger-than=768 \
    -c "$tests/freestanding.cpp" -o private.o
nm -u private.o | awk '$NF!="memcpy"&&$NF!="memset" {print; exit 1}'
echo "PASS freestanding kernel planner <=768-byte stack frames"
flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
# Share the pinned Intel/Mesa blob checks and untouched ANV initialization.
# Instrument the fixture in the disposable directory only.
python3 - "$testdir" "$width" "$height" <<'PY'
from pathlib import Path
import sys
src = Path(sys.argv[1])
setup = (src / 'tiles.sh').read_text()
marker = '"${CXX:-g++}" "${flags[@]}" -no-pie '
assert setup.count(marker) == 1
Path('setup.sh').write_text(setup.split(marker)[0])
text = (src / 'tiles.cpp').read_text()
# The large VP9 frame supports 4 columns. Use 8 for its invalid-grid control.
for old, new in [('constexpr unsigned w=640,h=384;',
                  f'constexpr unsigned w={sys.argv[2]},h={sys.argv[3]};'),
                 ('p.log2_tile_columns=2;', 'p.log2_tile_columns=w>=1920 ? 3:2;'),
                 ('int main(int argc', '#include "program.inc"\nint main(int argc'),
                 ('driver.inspect=inspect;', 'driver.inspect=program::inspectFrame;')]:
    assert text.count(old) == 1
    text = text.replace(old, new)
Path('main.cpp').write_text(text)
PY
source ./setup.sh
owner=()
if [[ -n ${N150_TILE_OWNER_REFERENCE:-} ]]; then source "$tests/owner.sh"; fi
[[ ${#intel[@]} -gt 0 && ${#tables[@]} -gt 0 ]]
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
if [[ ${N150_TILE_READBACK:-0} == loader ]]; then
    grep -Fxq '#define HAVE_VAAPI_RENKU 1' "$sdk/config.h"
    # Preserve the private frontend, real driver lookup, fd duplication
    # and display lifetime. Interpose only the Linux device boundary.
    cc -shared -fPIC -O2 -DHAVE_SECURE_GETENV \
        -DSYSCONFDIR="\"$work\"" -DVA_DRIVERS_PATH="\"$work\"" \
        -I"$va" -I"$va/va" "$va"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
        -Wl,-soname,libva.so.2 -Wl,--version-script,"$va/va/libva.syms" -Wl,--wrap=ioctl -ldl -o libva.so.2
    export LD_LIBRARY_PATH="$work:${LD_LIBRARY_PATH:-}"
    export LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$work/invalid"
    "${CXX:-g++}" "${flags[@]}" -DN150_TILE_WIDTH="$width" -DN150_TILE_HEIGHT="$height" \
        -no-pie "$tests/loader.cpp" "${owner[@]}" "${intel[@]}" "${tables[@]}" \
        -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=avpriv_open \
        "${libs[@]}" -lm -pthread -ldl -o program
else
    "${CXX:-g++}" "${flags[@]}" -no-pie main.cpp "${owner[@]}" "${intel[@]}" "${tables[@]}" \
        -Wl,--export-dynamic-symbol=__wrap_ioctl,--wrap=av_hwdevice_ctx_create \
        ./renku_iHD_drv_video.so "${libs[@]}" -lm -pthread -ldl -o program
fi
for bits in 8 10; do
    fmt=yuv420p
    if [[ $bits == 10 ]]; then fmt=yuv420p10le; fi
    for kind in av1 split vp9; do
        codec=av1
        encoder=(libaom-av1 -cpu-used 8 -tiles 2x2)
        if [[ $kind == split ]]; then encoder+=(-aom-params num-tile-groups=2); fi
        if [[ $kind == vp9 ]]; then
            codec=vp9
            encoder=(libvpx-vp9 -deadline realtime -speed 8 -tile-columns 1 -tile-rows 1)
        fi
        ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
            -i "testsrc2=size=${width}x${height}:rate=30,format=$fmt" -frames:v 6 \
            -c:v "${encoder[@]}" -lag-in-frames 0 -auto-alt-ref 0 -threads 1 -pix_fmt "$fmt" \
            -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
            -fflags +bitexact source.mkv
        ffmpeg -nostdin -loglevel info -y -i source.mkv -map 0:v:0 -c copy \
            -bsf:v trace_headers -f ivf source.ivf 2>source.trace
        python3 "$tests/reference.py" "$codec"
        if [[ $kind == av1 ]]; then
            cp reference.bin one-group.bin
        elif [[ $kind == split ]]; then
            # Same encoded tiles in OBU_FRAME and separate OBU_TILE_GROUPs.
            # Only the group size in the independent metadata can differ.
            python3 - <<'CHECK'
from pathlib import Path
one = bytearray(Path('one-group.bin').read_bytes())
split = Path('reference.bin').read_bytes()
pos = 0
for frame in range(6):
    assert one[pos+12] == 4 and split[pos+12] == 2
    one[pos+12] = 2
    pos += 32+int.from_bytes(one[pos:pos+4], 'little')
assert pos == len(split) and one == split
CHECK
        fi
        if [[ ${N150_TILE_READBACK:-0} != 0 ]]; then
            pixels=nv12
            if [[ $bits == 10 ]]; then pixels=p010le; fi
            ffmpeg -nostdin -loglevel error -xerror -y -threads 1 -filter_threads 1 -i source.mkv \
                -pix_fmt "$pixels" -threads 1 -f rawvideo pixels.raw
            N150_TILE_FILE=1 ./program source.mkv "$codec" "$bits"
            if [[ $N150_TILE_READBACK == loader && ${N150_TILE_REPLAY:-0} == 1 ]]; then
                seq=$(python3 -B "$tests/show-existing.py" "$codec" "$bits" "$width" "$height")
                N150_TILE_FILE=1 ./program show.mkv "$codec" "$bits" "show-$seq"
            fi
            if [[ $N150_TILE_READBACK == loader && $kind != split ]]; then
                for reason in stale depth; do
                    N150_TILE_FILE=1 ./program source.mkv "$codec" "$bits" "$reason" \
                        2>reject.log || { cat reject.log >&2; exit 1; }
                done
            fi
            rm pixels.raw
            if [[ $N150_TILE_READBACK == only || $N150_TILE_READBACK == loader ]]; then continue; fi
        fi
        ./program source.mkv "$codec" "$bits"
        if [[ -n ${N150_TILE_OWNER_REFERENCE:-} && $bits == 8 && $kind != split ]]; then
            failures=(1 2 5 6)
            if [[ $codec == av1 ]]; then
                failures+=(3 4 7 8 9 10)
                N150_TILE_SKIP_CDF=1 ./program source.mkv "$codec" "$bits" >no-update.log
                grep -F 'PASS disabled CDF writer unmapped' no-update.log
            fi
            for scenario in "${failures[@]}"; do
                log="error-$kind-$scenario.log"
                N150_TILE_FAULT=$scenario ./program source.mkv "$codec" "$bits" >"$log"
                grep -E "^PASS jobs $codec .*model_loads=1 carried=0 fault=$scenario VCS=NOT_RUN" "$log"
            done
        fi
    done
done
