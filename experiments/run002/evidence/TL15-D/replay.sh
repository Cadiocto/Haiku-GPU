#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
unset PYTHONOPTIMIZE PYTHONPATH
here=$(cd "$(dirname "$0")" && pwd -P)
cd "$here/../../../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=87e605b28c70a213e09511fd8c963a53cd8a0220
fixed=1c27f76876d6bebe95b9ebdfbf89f17232224695
cp "$here/independent.py" "$tmp"
for name in v2 fixed; do
    rev=$base
    if [[ $name == fixed ]]; then rev=$fixed; fi
    mkdir "$tmp/$name"
    git archive "$rev" | tar -xf - -C "$tmp/$name"
    if [[ $name == v2 ]]; then
        base64 -d "$here/../TL15-A/experiment-v2.patch.b64" >"$tmp/v2.patch"
        (cd "$tmp/v2" && git apply --check "$tmp/v2.patch" && git apply "$tmp/v2.patch")
    fi
    (cd "$tmp/$name" && python3 -B "$tmp/independent.py" "$name")
    cmp "$here/$name.log" "$tmp/$name.log"
done
python3 -B "$here/check-independent.py" "$tmp"
