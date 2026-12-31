#!/bin/bash
# SPDX-License-Identifier: MIT
# Paired actual software-GL runs; no hardware render node or GPU evidence.
set -euo pipefail
if [[ $# != 2 ]]; then echo "usage: $0 PATCHED_REPO KHRONOS_HEADERS" >&2; exit 2; fi
repo=$(realpath "$1")
headers=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=7f09d43c914e74babcb18c67fcdf49b1577163d9
src="$repo/experiments/run002/rcs"
mkdir "$work/base" "$work/fixed"
git -C "$repo" show "$base:experiments/run002/rcs/iris-client.cpp" > "$work/base/iris-client.cpp"
cp "$src/iris-client.cpp" "$work/fixed/iris-client.cpp"
python3 - "$work" <<'PY'
from pathlib import Path
import sys
for version in ('base','fixed'):
    p=Path(sys.argv[1])/version/'iris-client.cpp'
    for mode in ('texture','panel'):
        s=p.read_text()
        if mode=='texture':
            a='\t\t\tglActiveTexture(GL_TEXTURE0+layer);'
            assert s.count(a)==1
            s=s.replace(a,'\t\t\tif (layer==0 && seq==first+1) pixels[0][0][0]^=0x40;\n'+a)
        else:
            a='\tglActiveTexture(GL_TEXTURE0);\n\tglTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,height,width,0,GL_RGBA,GL_UNSIGNED_BYTE,bg);'
            assert s.count(a)==1
            s=s.replace(a,'\tbg[0]^=0x40;\n'+a)
        p.with_name(mode+'.cpp').write_text(s)
PY
for version in base fixed; do for mode in texture panel; do
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
        -fno-sanitize-recover=all -isystem "$headers" -I"$src" \
        "$work/$version/$mode.cpp" -ldl -o "$work/$version/$mode"
done; done
for driver in llvmpipe softpipe; do for version in base fixed; do for mode in texture panel; do
    rc=0
    LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=$driver MESA_SHADER_CACHE_DISABLE=true \
        "$work/$version/$mode" --texture-software >"$work/$version/$driver-$mode.log" 2>&1 || rc=$?
    printf '%s %s %s rc=%s ' "$driver" "$version" "$mode" "$rc"
    tail -1 "$work/$version/$driver-$mode.log"
    if [[ $version == base ]]; then
        test "$rc" = 0 && grep -q '^PASS adapter=' "$work/$version/$driver-$mode.log" || exit 1
    else
        test "$rc" = 1 && grep -q "^FAIL $mode pixels " "$work/$version/$driver-$mode.log" || exit 1
    fi
done; done; done
echo 'PASS paired actual software GL upload corruption refused; physical GPU=NOT_RUN'
