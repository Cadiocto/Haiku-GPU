#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run only with trusted source checkout 92cf3520 and Mesa 25.3.6 include/.
set -euo pipefail
c=$(realpath "$1")/experiments/run002/rcs
inc=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
g++ -std=c++17 -Wall -Wextra -Werror -O2 -fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie \
    -fsanitize=address,undefined -isystem "$inc" -I"$c" "$c/iris-client.cpp" -ldl -o cli
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false ASAN_OPTIONS=detect_leaks=0
for mode in --software --texture-software --check-texture-images --triangle-software --blend-software --depth-software --compute-software; do
    timeout 45 ./cli "$mode" > "log$mode"
    grep '^PASS adapter=llvmpipe .*scanout=NOT_RUN$' "log$mode"
done
