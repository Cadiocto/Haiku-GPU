#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from the repository root or the unpacked snapshot. Linux, local only.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
d=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(cd "$d" && sha256sum --quiet -c SHA256SUMS.txt)
sha256sum --quiet -c "$d/INPUTS.sha256"
bash "$d/sequence/check.sh" | diff -u "$d/sequence/host.log" -
echo "PASS two CPU sequence runs"
cp -R "$d/profile" "$tmp/profile"
rm "$tmp/profile/counts.csv"
python3 -B "$tmp/profile/count.py" | diff -u "$d/profile/profile.log" -
diff -u "$d/profile/counts.csv" "$tmp/profile/counts.csv"
python3 -B "$tmp/profile/summarise.py" | diff -u "$d/profile/summary.txt" -
echo "PASS four positive model cases and 80 rows"
python3 -B "$d/reuse/second.py" | diff -u "$d/reuse/host.log" -
echo "PASS four negative model cases"
