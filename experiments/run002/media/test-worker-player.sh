#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux-only linked worker plus upstream MediaPlayer methods. No VCS execution.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass pinned OS source}" && pwd)
sdk=$(cd "${2:?pass FFmpeg 7.1.6 headers}" && pwd)
va=$(cd "${3:?pass libva headers}" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -fPIC -shared -Wall -Wextra -Werror -O2 \
	-fsanitize=address,undefined -fno-sanitize-recover=all -isystem "$sdk" -isystem "$va" \
	"$here/../integration/NativeVaWorker.cpp" -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 \
	-o "$work/n150-va-worker.so"
export RUN002_TEST_WORKER_DSO="$work/n150-va-worker.so"
bash "$here/test-player.sh" "$os" --methods-only
