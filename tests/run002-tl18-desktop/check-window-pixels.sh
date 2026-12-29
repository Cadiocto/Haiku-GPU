#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
export LP_NUM_THREADS=${LP_NUM_THREADS:-4}
here=$(cd "$(dirname "$0")" && pwd)
run=$(cd "$here/../../experiments/run002" && pwd)
host=$(realpath -e "${1:?TL18 kit/reference/host}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
    -I"$run/rcs" -I"$run/research/tl17-window/present" -isystem "$host/khronos")
extra=()
if [[ ${PAIRS:-0} == 1 ]]; then
    flags+=(-DTEST_WINDOW_PAIRS -isystem "$host/ff-sdk")
    extra+=(-l:libavutil.so.59)
fi
if [[ ${SCALAR:-0} == 1 ]]; then flags+=(-U__SSE2__); fi
if [[ ${TIMING:-0} != 1 ]]; then flags+=(-fsanitize=undefined -fno-sanitize-recover=all); fi
"${CXX:-g++}" "${flags[@]}" "$here/window-pixels.cpp" "${extra[@]}" -ldl -o "$work/pixels"
if [[ ${TIMING:-0} != 1 ]]; then
    "$work/pixels"
    exit 0
fi
"$work/pixels" timing | tee "$work/pairs"
python3 -B - "$work/pairs" >&2 <<'PYTHON'
from pathlib import Path
import statistics
import sys


def ranks(seq):
    a = sorted(seq)
    return '/'.join(str(round(a[(len(a)*p+99)//100-1]/1000, 1)) for p in (50, 95, 99))


rows = [list(map(int, line.split())) for line in Path(sys.argv[1]).read_text().splitlines()]
if len(rows) != 240:
    raise ValueError('incomplete traces')
for i, row in enumerate(rows):
    if len(row) != 6 or row[:2] != [8 if i < 120 else 10, i % 120] or min(row[2:]) <= 0:
        raise ValueError('timing shape or value')
for bits in (8, 10):
    for name, i in (('elapsed', 2), ('process_cpu', 4)):
        old, new = ([x[j] for x in rows if x[0] == bits] for j in (i, i+1))
        wins = sum(y < x for x, y in zip(old, new))
        median = statistics.median(y-x for x, y in zip(old, new))
        print(bits, name, 'wins', wins, 'of', len(old), 'p50/p95/p99_us', ranks(old), ranks(new),
              'median_delta_us', round(median/1000, 1))
PYTHON
