#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Usage: bash replay-iris.sh BASE_SOURCE TREE_OF_EXTRACTED_IRIS42
set -euo pipefail
export LC_ALL=C
here=$(realpath "$(dirname "$0")")
root=$(realpath "$1")
traces=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
(cd "$traces" && sha256sum --quiet -c "$here/traces.sha256")
mkdir -p "$work/base"
while read -r sha name; do
    test "$(git hash-object "$root/$name")" = "$sha" || { echo "Use a clean #150 source for $name" >&2; exit 1; }
    mkdir -p "$work/base/$(dirname "$name")"
    cp "$root/$name" "$work/base/$name"
done < "$here/fixture-list.txt"
cp -R "$work/base" "$work/candidate"
cd "$work/candidate"
git apply --check "$here/iris-first-frame.patch" "$here/iris-ram-tests.patch" "$here/exchange-proposal.patch"
git apply "$here/iris-first-frame.patch" "$here/iris-ram-tests.patch" "$here/exchange-proposal.patch"
echo "Pinned inputs and three patches OK. Only the temporary copy has changed."
python3 -B "$here/check-session.py" "$work/base" "$traces" --baseline | tee "$work/base.log"
cmp "$work/base.log" "$here/session-before.log"
python3 -B "$here/check-session.py" "$PWD" "$traces" | tee "$work/after.log"
cmp "$work/after.log" "$here/session.log"
python3 -B "$here/check-first-frame.py" "$PWD" "$traces" | tee "$work/shapes.log"
cmp "$work/shapes.log" "$here/first-frame.log"
bash tests/run002-iris/check-file.sh | tee "$work/ram.log"
grep -q '8 mixed readers refused' "$work/ram.log"
echo "PASS TL18-LEAD150 host replay. Limit reproduced at request 6. GPU=NOT_RUN LIVE=NOT_BUILT"
