#!/bin/bash
# SPDX-License-Identifier: MIT
# Run only a Linux producer/compositor/transport model. No real device calls.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
desk="$here/../run002-tl18-desktop"
os=$(cd "${1:?RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d}" && pwd)
run=$(cd "$here/../../experiments/run002" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
h="$work/headers"
while read -r hash file; do
    test "$(git hash-object "$os/$file")" = "$hash" || { echo "region input drift $file" >&2; exit 1; }
    mkdir -p "$work/$(dirname "$file")"
    cp "$os/$file" "$work/$file"
done < <(awk '{print $1, "headers/"$2}' "$here/../run002-bview/renku-headers.git"; cat "$desk/regions.git")
python3 -B "$desk/stage.py" "$os" "$work" >&2
python3 -B - "$run" "$work" "$os" <<'PY'
from pathlib import Path
import sys
base, out, osdir = map(Path, sys.argv[1:])
# stage.py authenticated this same pinned upstream file.
draw = (osdir/'src/servers/app/drawing/DrawingEngine.cpp').read_text()
at = draw.index('void\nDrawingEngine::_CopyRect(')
(out/'scroll.inc').write_text(draw[at:draw.index('\n}', at)+2]+'\n')
service = (base/'kernel/NativeRenderService.cpp').read_text()
sig = 'status_t transferRegions('
assert service.count(sig) == 1
at = service.index(sig)
(out/'transfer.inc').write_text(service[at:service.index('\n}', at)+2]+'\n')
PY
cat > "$work/types.h" <<'CPP'
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <config/types.h>
typedef __haiku_addr_t addr_t;
CPP
# Keep the client header and object layout identical for both versions,
# even when the baseline comes from another checkout.
client="$work/N150FrameClient.cpp"
cp "${CLIENT_SOURCE:-$run/app_server/N150FrameClient.cpp}" "$client"
flags=(-std=gnu++20 -O2 -ffunction-sections -fdata-sections -pthread -I"$work" -I"$desk" -I"$run"
    -I"$run/app_server" -I"$run/render")
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all); fi
if [[ $(sha256sum "$client" | cut -d' ' -f1) == 94bf376136d75b6919b4d0ff4baaafb3c2b1b9a7afa4d299875e0d336b7c1813 ]]; then
    flags+=(-DOLD_CLIENT)
fi
kit=(-D__HAIKU__ -DREAL_REGION -include "$work/types.h" -Wno-multichar -isystem "$h"
    -isystem "$h/private/interface")
for dir in "$h/os" "$h/os/"{app,kernel,support,interface,storage,add-ons/graphics}; do
    kit+=(-isystem "$dir")
done
cxx=${CXX:-g++}
for unit in "$work"/src/kits/interface/{Rect,Region,RegionSupport}; do
    "$cxx" "${flags[@]}" "${kit[@]}" -c "$unit.cpp" -o "$work/${unit##*/}.o"
done
if [[ ${2:-} == --moves || ${2:-} == --compare-moves ]]; then
    [[ $# == 2 && -z ${CLIENT_SOURCE:-} ]]
    python3 -B "$here/moves.py" "$work" "$os"
    flags+=(-DMOVE_TEST -DPAIR_CLOCK)
    if [[ $2 == --compare-moves ]]; then
        [[ ${PAIRS:-0} -gt 0 ]]
        # Only the temporary client sees the A/B selector. Both runs
        # use the same staged CopyRegion and send one REGIONS per move.
        python3 -B - "$client" <<'PYTHON'
from pathlib import Path
import sys
path = Path(sys.argv[1])
src = path.read_text()
needle = 'const bool move=!layers && sparse && copies && count>1;'
assert src.count(needle) == 1
path.write_text('extern bool projectMove;\n'+src.replace(needle,
    'const bool move=projectMove && !layers && sparse && copies && count>1;'))
PYTHON
        flags+=(-DCOMPARE_MOVES)
    fi
    "$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -Wno-deprecated-copy \
        -c "$here/moves.cpp" -o "$work/moves.o"
    "$cxx" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/service.cpp" \
        "$client" "$run"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
    "$work/model" "${PAIRS:-0}"
    exit 0
fi
if [[ ${2:-} == --visible ]]; then
    [[ $# == 2 && -z ${CLIENT_SOURCE:-} ]]
    python3 -B "$here/visible.py" "$os" "$work"
    "$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -Wno-deprecated-copy \
        -c "$here/visible.cpp" -o "$work/visible.o"
    "$cxx" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/service.cpp" \
        "$client" "$run"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
    "$work/model"
    exit 0
fi
if [[ ${2:-} == --repeat-regions || ${2:-} == --compare-bands || ${2:-} == --mixed-bands
    || ${2:-} == --dense-bands || ${2:-} == --dense-rows ]]; then
    # Compare complete matching client/header pairs. The old layout differs.
    baseline=$(cd "${3:?pinned TL18 baseline tree}/experiments/run002/app_server" && pwd)
    out=${4:?empty output directory}
    [[ $# == 4 && -z ${CLIENT_SOURCE:-} && -z ${SANITIZE:-} ]]
    mkdir -p "$out"
    test -z "$(ls -A "$out")"
    mkdir "$work/old"
    cp "$baseline"/{N150FrameClient.h,N150FrameClient.cpp,N150ScreenDamage.cpp} "$work/old/"
    sed -n '/^status_t transferRegions(/,/^}/p' "$baseline/../kernel/NativeRenderService.cpp" >"$work/old/transfer.inc"
    printf '%s\n' "$2" >"$out/profile.txt"
    if [[ $2 != --repeat-regions ]]; then
        previous=2488a7708edae1640f42126c280333a17b2e7445f93800a1aafea4fd5b77c78a
        if [[ $2 == --dense-rows ]]; then
            previous=62933043b26b7ffe813450e252d206a3ab33357182283c7bfd9a3a21ddc9b1a2
        fi
        (cd "$work/old" && sha256sum --quiet -c - <<HASH
8507b12a294b6a58f714474b1894a1a199047321a6298684c5741193cb6c1ba8  transfer.inc
be5bb92fc129bfc095b2ef33536622bd8a8b8ba32a35e397c5ca7945257684fb  N150FrameClient.h
$previous  N150FrameClient.cpp
3216e8c2253f1a81e61516c64655743963256c9215b1d0d3389d09a9839cfe1f  N150ScreenDamage.cpp
HASH
        )
    else
        (cd "$work/old" && sha256sum --quiet -c - <<'HASH'
275592381fe7e2cf45696fa74ad491df2440d7235cc628ddecb040a4b0ad37ac  transfer.inc
83562978d614397805a981dc1c7afb4ae2108daa9ccf5adc3c2472fd2198127b  N150FrameClient.h
aba479140aa743b1c06283a95a7ae7e9f4148f3599cdb8c082a72e4f935926b4  N150FrameClient.cpp
b1e6a7010fb1106396234838bd48e60dceaf641868c7ec21b3f2b86205c02443  N150ScreenDamage.cpp
HASH
        )
    fi
    flags+=(-DPAIR_CLOCK)
    for version in old new; do
        source=$run/app_server
        if [[ $version == old ]]; then source=$work/old; fi
        (cd "$source" && sha256sum N150FrameClient.{h,cpp} N150ScreenDamage.cpp) >"$out/$version.sha256"
        transfer=$work
        if [[ $version == old ]]; then transfer=$work/old; fi
        (cd "$transfer" && sha256sum transfer.inc) >>"$out/$version.sha256"
        "$cxx" -I"$source" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror \
            -c "$here/region-repeats.cpp" -o "$work/load.o"
        "$cxx" -I"$source" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/service.cpp" \
            "$source"/{N150FrameClient,N150ScreenDamage}.cpp "$run/app_server/N150TiledRenderer.cpp" \
            -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model-$version"
    done
    python3 -B "$here/region-report.py" "$out" "$work" | tee "$out/summary.json"
    exit 0
fi
if [[ ${2:-} == --admission || ${2:-} == --check-admission ]]; then
    [[ -z ${CLIENT_SOURCE:-} ]]
    versions=(new)
    if [[ $2 == --admission ]]; then
        [[ $# == 4 && -z ${SANITIZE:-} ]]
        mkdir -p "$4"
        test -z "$(ls -A "$4")"
        versions=(old new)
        cp "$3" "$work/baseline.cpp"
        (cd "$work" && sha256sum --quiet -c - <<'HASH'
94d9ba2640b930c4920e777c4f2cb2a0a6b2424d62c72d41b069ee49a5447924  baseline.cpp
HASH
        )
        (cd "$work" && sha256sum baseline.cpp N150FrameClient.cpp regions.cpp transfer.inc scroll.inc) >"$4/inputs.sha256"
    else
        [[ $# == 2 ]]
    fi
    # Inject exactly the same host pause between preparation and EXEC in
    # temporary copies only. Deterministic boundary cases override the
    # second clock sample. Measured runs use the actual monotonic clock.
    python3 -B "$here/admission.py" --stage "$work"
    flags+=(-DPAIR_CLOCK -DADMISSION_PROBE -DTEST_LIMIT_US=8334)
    "$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -c "$here/load.cpp" -o "$work/load.o"
    for version in "${versions[@]}"; do
        source=$client
        if [[ $version == old ]]; then source=$work/baseline.cpp; fi
        "$cxx" "${flags[@]}" -DN150_LAYER_ADMISSION_US=TEST_LIMIT_US -Wall -Wextra -Werror -no-pie \
            "$work"/*.o "$here/service.cpp" "$source" "$run"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp \
            -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model-$version"
    done
    "$work/model-new" fault
    if [[ $2 == --check-admission ]]; then exit 0; fi
    python3 -B "$here/admission.py" "$work" "$4" | tee "$4/summary.json"
    exit 0
fi
if [[ ${2:-} == --mixed-clips ]]; then
    [[ $# == 4 && -z ${CLIENT_SOURCE:-} && -z ${SANITIZE:-} ]]
    mkdir -p "$4"
    test -z "$(ls -A "$4")"
    cp "$3" "$work/baseline.cpp"
    (cd "$work" && sha256sum --quiet -c - <<'HASH'
b284d9d8be2fecd887ae0a6bb5b8325d84e6501f5b9a914a8f43f71a047e6780  baseline.cpp
HASH
    )
    (cd "$work" && sha256sum baseline.cpp N150FrameClient.cpp regions.cpp transfer.inc scroll.inc) >"$4/inputs.sha256"
    flags+=(-DPAIR_CLOCK)
    "$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -c "$here/load.cpp" -o "$work/load.o"
    for version in old new; do
        source=$client
        if [[ $version == old ]]; then source=$work/baseline.cpp; fi
        "$cxx" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/service.cpp" \
            "$source" "$run"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp \
            -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model-$version"
    done
    python3 -B "$here/mixed-report.py" "$work" "$4" | tee "$4/summary.json"
    exit 0
fi
"$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -c "$here/load.cpp" -o "$work/load.o"
"$cxx" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/service.cpp" \
    "$client" "$run"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
"$work/model" "${FRAMES:-64}" > "$work/trace"
if [[ -n ${TRACE:-} ]]; then cp "$work/trace" "$TRACE"; fi
python3 -B "$here/report.py" "$work/trace" "$client"
