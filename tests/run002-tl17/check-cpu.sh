#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
base=experiments/run002
cat > "$d/test.cpp" <<'END'
#include "CandidateCpuScene.h"
int main(){ return n150_cpu_scene() ? 0 : 1; }
END
cp "$base/kernel/CandidateCpuScene.h" "$d/ok.h"
for mode in vector scalar; do
    flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$base/media" -I"$base/app_server")
    if [[ $mode == scalar ]]; then flags+=(-U__SSE2__); fi
    for target in good chroma angle; do
        case $target in
            good) cp "$d/ok.h" "$d/CandidateCpuScene.h" ;;
            chroma) sed 's/0,15,164/0,15,160/' "$d/ok.h" >"$d/CandidateCpuScene.h" ;;
            angle) sed 's/VideoRotation::Right/VideoRotation::Left/' "$d/ok.h" >"$d/CandidateCpuScene.h" ;;
        esac
        "${CXX:-g++}" "${flags[@]}" "$d/test.cpp" -o "$d/t"
        rc=0
        "$d/t" || rc=$?
        if [[ $target == good ]]; then test "$rc" = 0; else test "$rc" = 1; fi
        printf 'PASS CPU scene %s %s rc=%s\n' "$mode" "$target" "$rc"
    done
done
cat > "$d/frame.cpp" <<'END'
#include "CandidateFrameScene.h"
int main(){ return n150_frame_ram() ? 0 : 1; }
END
for mode in normal direction color guard; do
    src="$base/kernel/CandidateFrameScene.h"
    case $mode in
        normal) cp "$src" "$d/" ;;
        direction) sed 's/src+(y-y0)\*w/src+y*w/' "$src" >"$d/CandidateFrameScene.h" ;;
        color) sed 's/row\[x\]=p\[6\]/row[x]=p[6]^1/' "$src" >"$d/CandidateFrameScene.h" ;;
        guard) sed 's/bool ok=src/dst[n]^=1; bool ok=src/' "$src" >"$d/CandidateFrameScene.h" ;;
    esac
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
        -fno-sanitize-recover=all -I"$base" "$d/frame.cpp" -o "$d/frame"
    rc=0
    "$d/frame" || rc=$?
    if [[ $mode == normal ]]; then test "$rc" = 0; else test "$rc" = 1; fi
    printf 'PASS RAM frame %s rc=%s\n' "$mode" "$rc"
done
