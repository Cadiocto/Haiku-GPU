#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
if (( $# > 1 )); then echo "usage: $0 [PINNED_OS]" >&2; exit 2; fi
pin=
if (( $# )); then pin=$(realpath -e "$1"); fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
scene=$base/evidence/TL16-M2-START/sequence
m=tests/run002-m2-desktop
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pthread -fsanitize=thread -Wno-error=tsan -g -O1
    -fno-sanitize-recover=all -Itests/run002-mock -Itests/run002-buffer-lab -Itests/run002-tiled
    -I"$base" -I"$base/render" -I"$base/kernel" -I"$base/app_server" -I"$work")
python3 -B "$m/emit.py" "$work"
"${cxx[@]}" "$m/sampler.cpp" -o "$work/sampler"
"$work/sampler"
app=("$base/app_server/"{N150TiledRenderer,N150ScreenDamage}.cpp)
if [[ -n $pin ]]; then
    python3 -B "$m/pinned.py" "$pin" "$work"
    "${cxx[@]}" "$m/pinned.cpp" "${app[@]}" -o "$work/pinned"
    "$work/pinned"
fi
# The frozen input manifest remains bound to the baseline. Compare the
# unchanged no-device scene's output against its original log on new code.
"${cxx[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
"${cxx[@]}" -DTL16_DESKTOP tests/run002-tiled/renderer.cpp "$m/service.cpp" "$m/bench.cpp" "$work/driver.o" \
    "$base"/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp "$base/app_server/N150RenderAdapter.cpp" \
    "${app[@]}" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=malloc -o "$work/check"
"$work/check" --m2-faults
