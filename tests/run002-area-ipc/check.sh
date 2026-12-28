#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
base=$(cd "$(dirname "$0")" && pwd)
media=$(realpath "$base/../../experiments/run002/media")
h=$(realpath -e "${1:?RenkuOS Source root}/headers")
if [[ -n ${2:-} ]]; then sdk=$(realpath -e "$2"); fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
# Host FFmpeg and waitpid use Linux errno values. Load the RenkuOS status
# definitions first so glibc's <errno.h> supplies the host POSIX constants.
opts=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all
    -isystem "$h/os/kernel" -isystem "$h/os/support" -isystem "$h/os/storage"
    -isystem "$h/os" -isystem "$h" -include config/types.h -include OS.h -include errno.h
    -DPAGESIZE=4096 -I "$media")
if [[ ${N150_IPC_ASAN:-0} == 1 ]]; then
    opts+=(-fsanitize=address -fno-omit-frame-pointer -no-pie)
fi
git hash-object "$h/os/kernel/OS.h"
"${CXX:-g++}" "${opts[@]}" -c "$media/NativeAreaCheck.cpp" -o sample.o
PYTHONPATH="$media/../integration" python3 -B - <<'PY'
import verify
symbols = verify.run("readelf", "-Ws", "sample.o")
verify.area_imports(symbols)
for name in ("create_area", "clone_area", "set_area_protection", "delete_area",
             "_get_area_info", "create_port", "delete_port", "_get_port_info",
             "_get_port_message_info_etc", "read_port_etc", "write_port_etc"):
    try:
        verify.area_imports(symbols.replace(name, "detached"))
    except SystemExit as error:
        if name not in str(error):
            raise
    else:
        raise SystemExit("accepted missing OS.h call " + name)
print("PASS area object OS.h imports, 11 detached calls rejected")
PY
echo "Linux mock OS.h calls. Real fork, SOCK_SEQPACKET, mmap, mprotect."
"${CXX:-g++}" "${opts[@]}" sample.o "$base/MockOS.cpp" -o sample
timeout 30 ./sample
for fault in port-owner port-sender port-uid port-size port-code read-size session generation \
    serial-gap short-pitch bad-crop format reservation header clone-ack detached-ack release-ack \
    lost-release area-owner area-size area-writable area-executable clone-writable clone-error \
    still-mapped; do
    rc=0
    N150_AREA_FAULT=$fault timeout 10 ./sample >output 2>&1 || rc=$?
    if [[ $rc != 1 || $(cat output) != "FAIL N150 area IPC" ]]; then
        cat output
        echo "FAIL control $fault returned $rc"
        exit 1
    fi
    echo "PASS reject $fault"
done
if [[ -n ${2:-} ]]; then
    export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
    ipc="$media/../research/tl17-window/present/ipc"
    "${CXX:-g++}" "${opts[@]}" -DN150_TEST_AREAS -isystem "$sdk" "$ipc/main.cpp" \
        "$base/MockOS.cpp" -l:libEGL.so.1 -l:libGL.so.1 -l:libavformat.so.61 \
        -l:libavcodec.so.61 -l:libavutil.so.59 -o test
    run002_consume_clip() {
        cp clip.mkv "$codec$bits.mkv"
        local packing=nv12
        if [[ $bits == 10 ]]; then packing=p010le; fi
        ffmpeg -y -v error -xerror -nostdin -threads 1 -filter_threads 1 -hwaccel none -i clip.mkv \
            -map 0:v:0 -fps_mode passthrough -threads 1 -pix_fmt "$packing" -f rawvideo "$codec$bits.raw"
    }
    here=$media
    source "$here/generate-clips.sh"
    timeout --kill-after=5 180 ./test
fi
