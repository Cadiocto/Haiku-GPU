#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Usage: bash replay.sh CLEAN_CHECKOUT_78209f70 EXTRACTED_IRIS43
set -euo pipefail
export LC_ALL=C
here=$(realpath "$(dirname "$0")")
root=$(realpath "$1")
traces=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
(cd "$traces" && echo '38fc03c099756021e40c0f19696e63470153475247b168854f3cb66b88496a79  SHA256SUMS' | sha256sum --quiet -c - && sha256sum --quiet -c SHA256SUMS)
cd "$work"
while read -r sha name;do
    mkdir -p "$(dirname "$name")"
    cp "$root/$name" "$name"
done < "$here/inputs.sha256"
sha256sum --quiet -c "$here/inputs.sha256"
echo 'Verified 162 source files and Iris #43. Testing a temporary copy only.'
bash "$here/check-receipt.sh" "$work"
git apply --check "$here/iris-history.patch" "$here/passive-rows.patch"
git apply "$here/iris-history.patch" "$here/passive-rows.patch"
python3 -B "$here/check-history.py" "$work" "$traces" | tee history.out
cmp history.out "$here/history.log"
bash tests/run002-gop/run.sh
bash tests/run002-iris/check-file.sh
echo 'PASS CPU checks. Request 6 still refused. No active display path or GPU run.'
