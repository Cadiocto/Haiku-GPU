#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux EGL test and optional syntax/ABI check with the actual port headers.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002/rcs
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined
    -fno-sanitize-recover=all -I"$d")
if [[ -n ${KHRONOS_HEADERS:-} ]]; then cxx+=(-isystem "$KHRONOS_HEADERS"); fi
if [[ $# -ne 0 && $# -ne 2 ]]; then echo "check.sh [LIBDRM_INCLUDE_DIR MESA_ROOT]" >&2; exit 2; fi
if [[ $# -eq 2 ]]; then
    while read -r hash path; do
        test "$(git hash-object "$1/$path")" = "$hash"
    done < "$t/libdrm.git"
    rel=src/egl/drivers/haiku
    mkdir -p "$w/mesa/$rel" "$w/mesa/src/egl/main"
    cp "$2/$rel/egl_haiku.cpp" "$w/mesa/$rel/"
    cp "$2/src/egl/main/eglapi.c" "$w/mesa/src/egl/main/"
    pci=src/intel/dev/intel_device_info.c
    manager=src/gallium/drivers/iris/iris_bufmgr.c
    if [[ -f "$2/$pci" || -f "$2/$manager" ]]; then
        for file in "$pci" "$manager"; do
            mkdir -p "$w/mesa/$(dirname "$file")"
            cp "$2/$file" "$w/mesa/$file"
        done
        kmd=src/gallium/drivers/iris/i915/iris_kmd_backend.c
        backend="$2/$kmd"
        # The NEXT kit stores this pinned file in its CROSS reference.
        if [[ ! -f "$backend" && -f "$2/../../../TL18-CROSS/roles/mesa/$kmd" ]]; then
            backend="$2/../../../TL18-CROSS/roles/mesa/$kmd"
        fi
        mkdir -p "$w/mesa/$(dirname "$kmd")"
        cp "$backend" "$w/mesa/$kmd"
        python3 -B "$d/stage-iris.py" "$w/mesa"
        sed -n '/^   struct drm_i915_gem_exec_object2 \*validation_list =/,/^   free(index_for_handle);/p' \
            "$w/mesa/$kmd" >"$w/validation.inc"
        for mode in 0 1; do
            target=(-U__HAIKU__)
            if (( mode )); then target=(-D__HAIKU__ -U__linux__); fi
            "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
                -fno-sanitize-recover=all -I"$w" "${target[@]}" -DEXPECT_WA=$mode \
                "$t/validation.c" -o "$w/validation"
            "$w/validation"
        done
        test "$(git hash-object "$w/mesa/$pci")" = 34f2b1b2b647016d80452a240a08e7061f3d4dba
        test "$(git hash-object "$w/mesa/$manager")" = 589e26fac0df6f2ad89b7abc0df2d438b306b22b
    else
        # The TL18 recovery kit contains only the two EGL source files.
        python3 -B - "$d/stage-iris.py" "$w/mesa" <<'PYTHON'
from pathlib import Path
import runpy
import sys
runpy.run_path(sys.argv[1])['stage'](Path(sys.argv[2]), egl_fixture=True)
PYTHON
        echo 'KIT_EGL_ONLY=1 full Mesa checkout needed for PCI and bufmgr tests'
    fi
    if python3 -B "$d/stage-iris.py" "$w/mesa" 2>/dev/null; then exit 1; fi
    src="$w/mesa/$rel/egl_haiku.cpp"
    test "$(git hash-object "$src")" = c1bb420fff84d6a208692ad0386a51776c112aa6
    api="$w/mesa/src/egl/main/eglapi.c"
    test "$(git hash-object "$api")" = 26134400b960ab0f1c63c700ea46028ff43bf624
    cmp "$w/mesa/$rel/IrisNode.h" "$d/IrisNode.h"
    cmp "$w/mesa/$rel/IrisReceipts.h" "$d/IrisReceipts.h"
    sed -n '/^\/\/ RenkuOS private ABI/,$p' "$src" > "$w/export.inc"
    sed -n '/if (strcmp(procname, "eglRenkuIris.*V1")/,/^   }/p' "$api" > "$w/entry.inc"
    flags=(-isystem "$1" -I"$w" -D__HAIKU__ -U__linux__)
    echo 'PASS Mesa 236dab66 Haiku EGL staged, duplicate rejected'
    python3 -B "$t/loader.py" "$w" "${cxx[@]}" "${flags[@]}"
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -I"$w" -c "$t/entry.c" -o "$w/entry.o"
    "${cxx[@]}" "${flags[@]}" "$t/node.cpp" "$w/entry.o" -Wl,--wrap=ioctl -o "$w/node"
    "$w/node"
    sed -n '/^\/\/ Only the desktop owner/,/^}$/p' "$src" > "$w/open.inc"
    "${cxx[@]}" "${flags[@]}" "$t/fd.cpp" -Wl,--wrap=ioctl -o "$w/fd"
    "$w/fd"
    if [[ -f "$w/mesa/$pci" ]]; then
        sed -n '/RenkuOS pinned Iris PCI query/,/devinfo->no_hw = false;/p' "$w/mesa/$pci" > "$w/pci.inc"
        sed -n '/^iris_bufmgr_get_for_fd(int fd, bool bo_reuse)/,/^}$/p' "$w/mesa/$manager" > "$w/cache"
        { echo 'struct iris_bufmgr *'; cat "$w/cache"; } > "$w/manager.inc"
        for test in pci manager; do
            "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
                -fno-sanitize-recover=all -I"$d" "${flags[@]}" "$t/$test.c" \
                -Wl,--wrap=ioctl -o "$w/$test"
            "$w/$test"
        done
    fi
fi
"${cxx[@]}" "$d/iris-client.cpp" -ldl -o "$w/client"
if readelf -Wd "$w/client" | grep -E 'NEEDED.*\[lib(EGL|GL)'; then exit 1; fi
printf 'void absent(void) {}\n' | "${CC:-cc}" -shared -fPIC -x c - -o "$w/libEGL.so.1"
code=0
LD_LIBRARY_PATH="$w" "$w/client" --software >"$w/failure" || code=$?
grep -Fx 'UNSUPPORTED stage=egl-symbol-eglBindAPI' "$w/failure"
test "$code" = 77
echo 'PASS isolated GL dispatch and incomplete EGL rejected'
printf 'library unavailable' >"$w/libEGL.so.1"
code=0
LD_LIBRARY_PATH="$w" "$w/client" --require-iris >"$w/failure" || code=$?
test "$code" = 77
grep -Fx 'UNSUPPORTED stage=egl-load' "$w/failure"
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
"$w/client" --software
code=0
"$w/client" --require-iris >"$w/failure" || code=$?
grep -Fx 'UNSUPPORTED stage=software-renderer' "$w/failure"
test "$code" = 77
echo 'PASS llvmpipe refused as Iris, rc=77'
