#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the complete client, including close failure after a full write.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
include=$(realpath -e "${1:?Mesa include directory}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
unset N150_WINDOW_OUTPUT
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER="${GALLIUM_DRIVER:-llvmpipe}" MESA_SHADER_CACHE_DISABLE=true
src="$root/experiments/run002/rcs/iris-client.cpp"
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -I"$include")
cat >close.cpp <<'CPP'
#include <cstdio>
extern "C" int __real_fclose(FILE*);
extern "C" int __wrap_fclose(FILE* fp)
{
	const int fd=fileno(fp);
	const int rc=__real_fclose(fp);
	return fd==3 ? EOF:rc;
}
CPP
g++ "${flags[@]}" "$src" -ldl -o client
g++ "${flags[@]}" "$src" close.cpp -Wl,--wrap=fclose -ldl -o late
for scene in blend depth; do
    mode="--$scene-software"
    ./client "$mode" 3>disabled >ok
    test ! -s disabled
    N150_WINDOW_OUTPUT=3 ./client "$mode" 3>"$scene" >exported
    cmp ok exported
    grep -q "^PASS adapter=$GALLIUM_DRIVER " ok
    test "$(wc -c <"$scene")" = 131072
    for error in closed full bad close; do
        rc=0
        {
            case "$error" in
                closed) N150_WINDOW_OUTPUT=3 ./client "$mode" 3>&- ;;
                full) N150_WINDOW_OUTPUT=3 ./client "$mode" 3>/dev/full ;;
                bad) N150_WINDOW_OUTPUT=7 ./client "$mode" 3>bad ;;
                close) N150_WINDOW_OUTPUT=3 ./late "$mode" 3>late.rgba ;;
            esac
        } >result 2>&1 || rc=$?
        test "$rc" = 1
        grep -Fxq 'FAIL picture transport' result
        if grep -q '^PASS' result; then exit 1; fi
    done
    test ! -s bad
    cmp "$scene" late.rgba
done
cat blend depth >ordered
echo 'e2ea290401f8c03db281b98330859dcf571263d6d887084ff1ad7a13f6fd309a  ordered' | sha256sum -c
echo "PASS $GALLIUM_DRIVER RGBA blend 1,17 depth 1,17 bytes=262144 transport_refusals=8 GPU=NOT_RUN"
