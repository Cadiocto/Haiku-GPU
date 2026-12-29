#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise real BRegion operations and patched Compositor methods on Linux.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d}" && pwd)
app=$(cd "$here/../../experiments/run002/app_server" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
h="$work/headers"
while read -r hash file; do
    test "$(git hash-object "$os/$file")" = "$hash" || { echo "region input drift $file" >&2; exit 1; }
    mkdir -p "$work/$(dirname "$file")"
    cp "$os/$file" "$work/$file"
done < <(awk '{print $1, "headers/"$2}' "$here/../run002-bview/renku-headers.git"; cat "$here/regions.git")
python3 -B "$here/stage.py" "$os" "$work"
cat > "$work/types.h" <<'CPP'
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <config/types.h>
typedef __haiku_addr_t addr_t;
CPP
flags=(-DREAL_REGION -std=gnu++17 -O2 -ffunction-sections -fdata-sections
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all
    -I"$here" -I"$app" -I"$app/../render")
kit=(-D__HAIKU__ -include "$work/types.h" -Wno-multichar -isystem "$h"
    -isystem "$h/private/interface")
for dir in "$h/os" "$h/os/"{app,kernel,support,interface,storage,add-ons/graphics}; do
    kit+=(-isystem "$dir")
done
cxx=${CXX:-g++}
for unit in "$work"/src/kits/interface/{Rect,Region,RegionSupport}; do
    "$cxx" "${flags[@]}" "${kit[@]}" -c "$unit.cpp" -o "$work/${unit##*/}.o"
done
"$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -c "$work/regions.cpp" -o "$work/scene.o"
"$cxx" "${flags[@]}" -Wall -Wextra -Werror -no-pie "$work"/*.o "$here/model.cpp" \
    "$app"/{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
"$work/model"
echo 'HOST_RENKU_REGION=PASS REAL_REGION=1 IOCTL=WRAPPED GPU=NOT_RUN'
