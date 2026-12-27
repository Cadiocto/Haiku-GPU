#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
unset PYTHONOPTIMIZE
cd "$(dirname "$0")"
log=logs
live=${1:-artifacts/live.zip}
diag=${2:-artifacts/diagnostics.zip}
test -r "$live" && test -r "$diag"
test -r ../components/outputs.zip || echo "External component cross-check omitted (standalone Live only)"
read -r sha rid number < <(python3 -B -c "import json; d=json.load(open('logs/run.json'));print(d['head_sha'],d['id'],d['run_number'])")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
iso=$tmp/RenkuOS-N150-BCS0-Live.iso
unzip -p "$live" RenkuOS-N150-BCS0-Live.iso > "$iso"
p() { python3 -B "replay/$1.py" "${@:2}"; }
python3 -B - "$live" "$diag" <<'PY'
import sys,zipfile
from pathlib import Path
with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.read("CP37D-BCS0-RESULT.txt")==Path("logs/live-result.txt").read_bytes()
    assert z.read("SHA256SUMS")==Path("logs/contents.sha256").read_bytes()
PY
p check-run "$log/run.json" "$log/artifacts.json" "$diag"
p verify-live "$live" "$diag" "$sha" "$rid"
p verify-live-extra "$live" "$diag" "$iso" "$sha" "$rid" "$number" --github "$log/run.json" "$log/artifacts.json"
p check-loader "$iso" "$diag"
p verify-native "$diag"
p closure "$iso"
if [[ -f ../components/outputs.zip ]]; then p closure "$iso" ../components/outputs.zip; fi
python3 -B source/experiments/run002/boot/check-live-closure.py "$iso"
p inspect-image "$iso" "$diag"
p abi07 "$diag"
p linkage "$diag"
p literals "$diag"
p arguments "$diag"
p return-proof "$diag"
p submission-proof "$diag"
p test-submission-proof "$diag"
p test-verify-live-extra replay/verify-live.py
echo 'CP37-D STATIC REPLAY PASS'
