#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -g -fsanitize="${SANITIZE:-undefined}" \
 -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -Itests/run002-vcs-owner -Itests/run002-mock -I"$d" -DN150_DESKTOP_SESSION -I"$d/boot" -I"$d/owner" \
 -I"$d/kernel" -I"$d/render" -I"$d/media" -Itests/run002-buffer-lab -Itests/run002-tiled \
 -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1 \
 tests/run002-vcs-owner/main.cpp "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache}.cpp -o "$tmp/test"
"$tmp/test"
for scenario in 1 2 3 4 5 6 7 8; do "$tmp/test" "$scenario"; done
echo 'PASS VD0 close scenarios=8 no-LOAD, drift, revoked lease, pin refusal, release failure VCS=NOT_RUN'
