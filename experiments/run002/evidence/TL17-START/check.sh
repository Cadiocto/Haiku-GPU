#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from the pinned project root, no Git history needed.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
D=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(cd "$D" && sha256sum --quiet -c SHA256SUMS.txt)
for x in batch generations media profile; do
    (cd "$D/$x" && sha256sum --quiet -c SHA256SUMS.txt)
    sha256sum --quiet -c "$D/$x/INPUTS.sha256"
done
check_case() {
    local expected=$1
    shift
    "$@" > "$tmp/result"
    diff -u "$D/$expected" "$tmp/result"
    echo "PASS $expected"
}
check_case profile/config.log bash "$D/profile/config.sh"
check_case profile/profile.log python3 -B "$D/profile/profile.py"
check_case batch/host.log bash "$D/batch/check.sh"
check_case generations/result.log python3 -B "$D/generations/experiment.py"
check_case media/host.log bash "$D/media/check.sh"
echo "PASS TL17-START Linux host only"
