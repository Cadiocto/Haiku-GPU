#!/bin/bash
# SPDX-License-Identifier: MIT
# Opt-in and offline: prepare only the minimum Live package manifest.
# Never add this candidate to a stock RC2 release or the installed OS.
set -euo pipefail
os=$(cd "${1:?pass disposable staged RenkuOS checkout}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test -f "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/DisplayPublisher.inc"
test -f "$os/src/add-ons/kernel/bus_managers/pci/NativePciLease.inc"
manifest="$os/build/jam/images/definitions/minimum"
self=$(cd "$(dirname "$0")" && pwd)
capture="$os/data/config/boot/UserBootscript"
config="$os/build/jam/UserBuildConfig"
grep -Eq '^HAIKU_IMAGE_LABEL = "(N150ProbeV5|N150LabLive)" ;$' "$config"
# Validate the actual logged block, not just mention of an executable.
# A probe emitted outside this redirect can disappear from the report.
python3 - "$capture" "$self/../kernel/live-capture.sh" <<'PY_CHECK'
from pathlib import Path
import sys
boot, capture = (Path(arg).read_text() for arg in sys.argv[1:])
if boot.count(capture.rstrip()) != 1:
    raise SystemExit("refused: expected the canonical redirected Live capture block")
PY_CHECK
git -C "$os" apply --unidiff-zero --check "$self/live-boot.patch"
git -C "$os" apply --unidiff-zero "$self/live-boot.patch"
sed -i '/^[[:space:]]*n150_display_owner$/a\	n150_platform_46d4_contract' "$os/build/jam/packages/Haiku"
grep -qw n150_platform_46d4_contract "$os/build/jam/packages/Haiku"
python3 - "$manifest" <<'PY'
from pathlib import Path
import re
import sys
p=Path(sys.argv[1])
s=p.read_text()
needle=re.compile(r'(?m)^([ \t]+)intel_extreme[ \t]*$')
if len(needle.findall(s))!=1 or re.search(r'(?m)^\s*intel_extreme_n150_candidate\s*$',s):
    raise SystemExit('refused: expected exactly one original and zero candidate entries')
for acc in ('intel_extreme.accelerant','intel_extreme_n150.accelerant'):
    if len(re.findall(r'(?m)^\s*'+re.escape(acc)+r'\s*$',s))!=1:
        raise SystemExit('refused: missing or duplicate RC2 accelerant')
result=needle.sub(r'\1intel_extreme_n150_candidate',s)
app=re.compile(r'(?m)^([ 	]+)n150-report[ 	]*$')
if len(app.findall(result))!=1 or re.search(r'(?m)^\s*n150-candidate-report\s*$',result):
    raise SystemExit('refused: expected the standard report and zero candidate reporters')
result=app.sub(r'\1n150-report\n\1n150-candidate-report',result)
p.write_text(result)
PY
# Scope the selector to the disposable checkout and keep the original RC2
# image/three release payloads elsewhere. Only one Intel kernel driver in
# this manifest; verify actual BFS/HPKG membership before any distribution.
sed -Ei 's/"N150(ProbeV5|LabLive)"/"N150CandidateLab"/' "$config"
