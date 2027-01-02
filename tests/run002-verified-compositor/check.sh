#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux RAM and local port models. No image, install, device or native execution.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 TL18_PROFILE=0 TL18_LATE_ROTATION=0
here=$(cd "$(dirname "$0")" && pwd)
bash "$here/check-qualification-epoch.sh"
desk="$here/../run002-tl18-desktop"
load="$here/../run002-desktop-load"
os=$(cd "${1:?full RenkuOS checkout 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d}" && pwd)
run=$(cd "$here/../../experiments/run002" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
h="$work/headers"
while read -r hash file; do
    test "$(git hash-object "$os/$file")" = "$hash" || { echo "region drift $file" >&2; exit 1; }
    mkdir -p "$work/$(dirname "$file")"
    cp "$os/$file" "$work/$file"
done < <(awk '{print $1, "headers/"$2}' "$here/../run002-bview/renku-headers.git"; cat "$desk/regions.git")
model_unit=probe.cpp
if [[ $# == 2 && ( $2 == --ram-panel || $2 == --ram-control ) ]]; then
    python3 -B "$here/prepare.py" "$os" "$work" --late
    python3 -B "$here/prepare-bound.py" "$os" "$work" --ram-panel
    model_unit=probe-card.cpp
elif [[ $# == 2 && $2 == --bound ]]; then
    python3 -B "$here/prepare.py" "$os" "$work" --late
    python3 -B "$here/prepare-bound.py" "$os" "$work"
    model_unit=probe-bound.cpp
else
    python3 -B "$here/prepare.py" "$os" "$work" "${@:2}"
fi
draw="$work/tree/src/servers/app/drawing"
sed -n '/^status_t transferRegions(/,/^}/p' "$run/kernel/NativeRenderService.cpp" >"$work/transfer.inc"
cat > "$work/types.h" <<'CPP'
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <config/types.h>
typedef __haiku_addr_t addr_t;
CPP
mkdir "$work/ports"
touch "$work/ports/"{fs_info.h,image.h}
printf '#include "ports-kit.h"\nconstexpr int B_OK=0;\ninline int64_t system_time() { return porttest::tick; }\n' >"$work/ports/OS.h"
flags=(-std=gnu++17 -O2 -ffunction-sections -fdata-sections -pthread -I"$work" -I"$draw"
    -I"$here" -I"$desk" -I"$load" -I"$run")
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all); fi
if grep -q N150_FRAME_DEFERRED "$draw/RenderFrameAbi.h"; then flags+=(-DHAVE_DEFERRED); fi
kit=(-D__HAIKU__ -include "$work/types.h" -Wno-multichar -isystem "$h"
    -isystem "$h/private/interface")
for dir in "$h/os" "$h/os/"{app,kernel,support,interface,storage,add-ons/graphics}; do
    kit+=(-isystem "$dir")
done
cxx=${CXX:-g++}
if [[ ${2:-} == --ram-control ]]; then
    python3 -B "$run/app_server/stage-ram-control.py" "$work/tree" "$work/desktop.sha256" --stage-ram-control
    flags+=(-DRAM_PANEL_BRIDGE)
    "$cxx" "${flags[@]}" -Wall -Wextra -Werror -I"$work/ports" \
        -c "$here/panel-command.cpp" -o "$work/panel-command.o"
fi
if [[ $model_unit == probe-bound.cpp || $model_unit == probe-card.cpp ]]; then
    mkdir "$work/console"
    python3 -B "$here/../run002-gop/prepare.py" "$work/console"
    "$cxx" "${flags[@]}" -Wall -Wextra -Werror -I"$work/console" \
        -I"$work/console/headers/private/kernel" -DN150_DESKTOP_SESSION \
        -c "$here/console-bound.cpp" -o "$work/console/console.o"
    objcopy --redefine-sym main=standalone_console_main "$work/console/console.o" "$work/console.o"
fi
for unit in "$work"/src/kits/interface/{Rect,Region,RegionSupport}; do
    "$cxx" "${flags[@]}" "${kit[@]}" -c "$unit.cpp" -o "$work/${unit##*/}.o"
done
"$cxx" "${flags[@]}" "${kit[@]}" -Wall -Wextra -Werror -Wno-deprecated-copy \
    -c "$here/$model_unit" -o "$work/probe.o"
"$cxx" "${flags[@]}" -Wall -Wextra -Werror -I"$work/ports" -no-pie "$work"/*.o "$work/service.cpp" \
    "$draw"/{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp \
    -Wl,--gc-sections,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model"
if [[ ${2:-} == --late ]]; then
    for marker in compose_wait compose_turn compose_probe compose_start; do
        grep -aq "TL18 $marker" "$work/model"
    done
    objdump -dC "$work/model" > "$work/host.s"
    for method in VerifyDesktopComposition TryDesktopLayers; do
        sed -n "/^[0-9a-f]* <AccelerantHWInterface::$method(.*)>:/,/^$/p" "$work/host.s" \
            | grep 'call.*<n150_render::FrameClient::submit(' > /dev/null
    done
    echo 'HOST_TURN_ELF=PASS CALL=FrameClient::submit IOCTL=WRAPPED'
fi
if [[ $model_unit == probe-card.cpp ]]; then
    for scenario in turn90 turn270 portrait foreign noquery delayed rejected cancelled bind probe stop unknown stale lost write rollback retry; do
        "$work/model" "$scenario"
    done
    if [[ ${2:-} == --ram-control ]]; then
        echo 'HOST_RAM_CONTROL=PASS cases=17 app_server=HOST ports=MODEL GPU=NOT_RUN'
    fi
elif [[ $model_unit == probe-bound.cpp ]]; then
    # Fresh simulated boot for each handback. Reopening a retired
    # publisher in a single process would bypass the one-use gate.
    for angle in 90 270; do
        "$work/model" "$angle"
        for saved in 0 1; do
            "$work/model" "$angle" "$saved"
        done
    done
fi
"$work/model"
