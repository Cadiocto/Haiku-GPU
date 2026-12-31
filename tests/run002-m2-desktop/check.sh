#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
if (( $# > 1 )); then echo "usage: $0 [PINNED_OS]" >&2; exit 2; fi
pin=
if (( $# )); then pin=$(realpath -e "$1"); fi
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
scene=$base/evidence/TL16-M2-START/sequence
m=tests/run002-m2-desktop
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pthread -fsanitize=undefined
    -fno-sanitize-recover=all -Itests/run002-mock -Itests/run002-buffer-lab -Itests/run002-tiled
    -I"$base" -I"$base/render" -I"$base/kernel" -I"$base/app_server" -I"$work")
python3 -B "$m/emit.py" "$work"
"${cxx[@]}" "$m/sampler.cpp" -o "$work/sampler"
"$work/sampler"
app=("$base/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp)
if [[ -n $pin ]]; then
    python3 -B "$m/pinned.py" "$pin" "$work"
    python3 -B "$m/check-cursor-alpha.py" "$pin/src/servers/app/drawing/HWInterface.cpp"
    "${cxx[@]}" "$m/pinned.cpp" "${app[@]}" -o "$work/pinned"
    "$work/pinned"
fi
# The frozen input manifest remains bound to the baseline. Compare the
# unchanged no-device scene's output against its original log on new code.
for mode in default scalar; do
    flags=()
    if [[ $mode == scalar ]]; then flags=(-U__SSE2__); fi
    "${cxx[@]}" "${flags[@]}" "$scene/sequence.cpp" "${app[@]}" -o "$work/sequence"
    printf '%s ' "$mode"
    "$work/sequence"
done | tee "$work/sequence.log"
diff -u "$scene/host.log" "$work/sequence.log"
"${cxx[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
"${cxx[@]}" -DTL16_DESKTOP tests/run002-tiled/renderer.cpp "$m/service.cpp" "$m/bench.cpp" "$work/driver.o" \
    "$base"/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp "$base/app_server/N150RenderAdapter.cpp" \
    "${app[@]}" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=malloc -o "$work/check"
"$work/check" --m2-desktop
"$work/check" --m2-faults
for scene in small scroll damage full mixed; do
    for mode in cpu simple reuse; do
        "$work/check" --m2-bench "$mode" "$scene"
    done
done
