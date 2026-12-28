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
    python3 -B "$d/stage-iris.py" "$w/mesa"
    if python3 -B "$d/stage-iris.py" "$w/mesa" 2>/dev/null; then exit 1; fi
    src="$w/mesa/$rel/egl_haiku.cpp"
    test "$(git hash-object "$src")" = 5aa449fd555c2167386934942949a953918c1d07
    api="$w/mesa/src/egl/main/eglapi.c"
    test "$(git hash-object "$api")" = 26134400b960ab0f1c63c700ea46028ff43bf624
    cmp "$w/mesa/$rel/IrisNode.h" "$d/IrisNode.h"
    cmp "$w/mesa/$rel/IrisReceipts.h" "$d/IrisReceipts.h"
    sed -n '/^\/\/ RenkuOS private ABI/,$p' "$src" > "$w/export.inc"
    sed -n '/if (strcmp(procname, "eglRenkuIris.*V1")/,/^   }/p' "$api" > "$w/entry.inc"
    flags=(-isystem "$1" -I"$w" -D__HAIKU__ -U__linux__)
    echo 'PASS Mesa 236dab66 Haiku EGL staged, duplicate rejected'
    "${cxx[@]}" "${flags[@]}" -fsyntax-only "$d/iris-client.cpp"
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -I"$w" -c "$t/entry.c" -o "$w/entry.o"
    "${cxx[@]}" "${flags[@]}" "$t/node.cpp" "$w/entry.o" -Wl,--wrap=ioctl -o "$w/node"
    "$w/node"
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
