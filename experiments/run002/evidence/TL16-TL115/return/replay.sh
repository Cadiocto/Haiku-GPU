#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# From the BUILD source root, run bash <path>/replay.sh <new outside-directory>
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
d=$(cd "$(dirname "$0")" && pwd -P)
out=$(realpath -m "${1:?new output directory}")
mkdir "$out"
export TMPDIR="$out"
export TL_PREPARE="$d/prepare.py"
sed -e 's@^cd "$(dirname "$0")/../.."@:@' -e '/^python3 -B .*fixture.py/a python3 -B "$TL_PREPARE" "$work"' -e '/^"\$work\/flow" 2/,$d' tests/run002-m2-live/check.sh > "$out/build.sh"
cat >> "$out/build.sh" <<'RUN'
ulimit -c 0
for id in 15 8 9 10 11 12 13 14 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30; do
    for at in 2 3; do
    if [[ $id == 15 && $at == 3 || $id == 13 && $at == 2 ]]; then continue; fi
    log="$TMPDIR/f$id-$at.log"
    TL_AT=$at TL_FAULT=$id "$work/flow" > "$log" 2>&1 || { tail -5 "$log"; continue; }
    echo "$id at=$at rc=0 rows=$(grep -c ^TLR "$log")"
    grep ^TLR "$log" >> "$TMPDIR/seen.log"
    done
done
RUN
bash "$out/build.sh"
test "$(wc -l < "$out/seen.log")" = 176
if test -f "$d/summary.log"; then diff -u "$d/summary.log" "$out/seen.log"; fi
python3 -B "$d/check.py" "$out/seen.log"
