#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
ulimit -c 0
if (( $# > 1 )); then echo 'usage: check-shared-series.sh [IRIS_ARTIFACT]' >&2; exit 2; fi
if (( $# )); then traces=$(realpath -e "$1"); fi
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize="${SANITIZE:-undefined}" \
    -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -I"$d/kernel" -I"$d" -I"$d/rcs" \
    -Itests/run002-buffer-lab -Itests/run002-mock -DN150_DESKTOP_IRIS \
    -ffunction-sections -fdata-sections "$t/shared-series.cpp" -Wl,--gc-sections -o "$w/series"
"$w/series"
if (( $# )); then
    python3 -B "$t/replay-shared-series.py" "$traces" "$w/series"
fi
