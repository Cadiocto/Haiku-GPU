#!/bin/bash
# SPDX-License-Identifier: MIT
# Opt-in host test only. On the private Haiku build use iris-client --check-texture-images.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002/rcs
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fno-exceptions -fno-rtti
    -fsanitize=undefined -fno-sanitize-recover=all)
if [[ -n ${KHRONOS_HEADERS:-} ]]; then cxx+=(-isystem "$KHRONOS_HEADERS"); fi
"${cxx[@]}" "$d/iris-client.cpp" -ldl -o "$w/client"
readelf -Wd "$w/client" > "$w/elf.txt"
if grep -E 'NEEDED.*\[lib(EGL|GL)' "$w/elf.txt"; then exit 1; fi
export LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true
for driver in llvmpipe softpipe; do
    GALLIUM_DRIVER=$driver "$w/client" --check-texture-images | tee "$w/images"
    grep -Fxq "PASS adapter=$driver cycles=2 independent_contexts=4 images=8 formats=R8UI,RG8UI,R16UI,RG16UI exact_bytes=6534 updates=4 after_destroy=8 rejected=24 cpu_upload=1 cpu_readback=1 rcs_receipts=NOT_RUN scanout=NOT_RUN" "$w/images"
done
# Compile the private loader branch against host EGL and existing private
# query stubs. Keep the loader's file identity checks active in this process.
mkdir -p "$w/loader/cpu"
ln -s "$(realpath -e "$("${CC:-cc}" -print-file-name=libdrm.so.2)")" "$w/loader/cpu/libdrm.so.2"
"${cxx[@]}" -D__HAIKU__ -U__linux__ "-DN150_IRIS_LIBDIR=\"$w/loader/package/\"" \
    "$d/iris-client.cpp" -ldl -o "$w/loader/client"
python3 -B "$t/context-loader.py" "$w" --texture-images
