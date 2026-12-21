#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Select the isolated candidate only in the disposable CP37-D Live tree.
set -euo pipefail
os=$(cd "${1:?usage: select-candidate-bcs0-live.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
self=$(cd "$(dirname "$0")" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test ! -e "$os/.cp37d-bcs0-selector"
test -f "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/DisplayPublisher.inc"
test -f "$os/src/add-ons/kernel/bus_managers/pci/NativePciLease.inc"
test -f "$os/src/add-ons/kernel/bus_managers/acpi/VtdAmlHooks.inc"
test -f "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"
test -f "$os/src/add-ons/kernel/generic/n150_offscreen_review/Run002Module.cpp"
test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"

boot="$os/data/config/boot/UserBootscript"
minimum="$os/build/jam/images/definitions/minimum"
packages="$os/build/jam/packages/Haiku"
config="$os/build/jam/UserBuildConfig"
python3 - "$boot" "$self/../kernel/live-capture-bcs0.sh" <<'PY'
from pathlib import Path
import sys
boot,capture=(Path(x).read_text() for x in sys.argv[1:])
block=capture.rstrip()
if boot.count(block) != 1:
    raise SystemExit("refused: canonical BCS0 read-only capture block missing or duplicated")
if "NativeRender" in capture or "Rcs" in capture or "n150-render" in capture:
    raise SystemExit("refused: non-BCS0 capture dependency")
if "/system/bin/n150-report" not in capture or "/system/bin/n150-candidate-report" not in capture:
    raise SystemExit("refused: both read-only reports must be captured")
PY

git -C "$os" apply --unidiff-zero --check "$self/live-boot.patch"
git -C "$os" apply --unidiff-zero "$self/live-boot.patch"

python3 - "$minimum" "$packages" "$config" <<'PY'
from pathlib import Path
import re,sys
minimum,packages,config=map(Path,sys.argv[1:])
s=minimum.read_text()

def replace_once(pattern,text,replacement,label):
    matches=list(re.finditer(pattern,text,re.M))
    if len(matches)!=1:
        raise SystemExit(f"{label}: expected exactly one line, found {len(matches)}")
    return re.sub(pattern,replacement,text,count=1,flags=re.M)

# Only the disposable Live selector changes the graphics kernel owner.
s=replace_once(r'^([ \t]*)intel_extreme[ \t]*$',s,
    r'\1intel_extreme_n150_candidate','minimum Intel kernel driver')
if len(re.findall(r'(?m)^[ \t]*intel_extreme_n150_candidate[ \t]*$',s)) != 1:
    raise SystemExit("minimum must contain exactly one candidate driver")
if len(re.findall(r'(?m)^[ \t]*intel_extreme\.accelerant[ \t]*$',s)) != 1:
    raise SystemExit("RC2 accelerant missing/duplicated")
if len(re.findall(r'(?m)^[ \t]*intel_extreme_n150\.accelerant[ \t]*$',s)) != 1:
    raise SystemExit("N150 RC2 accelerant missing/duplicated")
if re.search(r'(?m)^[ \t]*intel_extreme[ \t]*$',s):
    raise SystemExit("stock Intel kernel driver must not coexist with candidate")
s=replace_once(r'^([ \t]*)n150-report[ \t]*$',s,
    r'\1n150-report\n\1n150-candidate-report','minimum candidate report utility')
minimum.write_text(s)

p=packages.read_text()
p=replace_once(r'^(AddFilesToPackage add-ons kernel generic :\n[ \t]+n150_offscreen_review\n[ \t]+n150_display_owner)$',
    p,r'\1\n\tn150_platform_46d4_contract','Haiku platform contract module')
for name in ("n150_offscreen_review","n150_display_owner","n150_platform_46d4_contract"):
    if len(re.findall(r'(?m)^[ \t]*'+re.escape(name)+r'[ \t]*$',p)) != 1:
        raise SystemExit(f"{name}: package entry missing/duplicated")
if len(re.findall(r'(?m)^[ \t]*<driver>n150_run002[ \t]*$',p)) != 1:
    raise SystemExit("read-only report driver package entry missing/duplicated")
if any(x in p for x in ("n150_render","n150-render","n150_buffer_lab","n150-buffer-lab")):
    raise SystemExit("renderer/buffer laboratory package entry found")
packages.write_text(p)

c=config.read_text()
old='HAIKU_IMAGE_LABEL = "N150ProbeV5" ;'
if c.count(old) != 1:
    raise SystemExit("unexpected base BCS0 image label")
config.write_text(c.replace(old,'HAIKU_IMAGE_LABEL = "N150CandidateLab" ;',1))
PY

grep -Eq '^[[:space:]]*intel_extreme_n150_candidate[[:space:]]*$' "$minimum"
grep -Eq '^[[:space:]]*n150-candidate-report[[:space:]]*$' "$minimum"
for name in n150_offscreen_review n150_display_owner n150_platform_46d4_contract; do
  test "$(grep -Ec "^[[:space:]]*$name[[:space:]]*$" "$packages")" -eq 1
done
if grep -Eq 'n150_render|n150-render-client|n150_buffer_lab|n150-buffer-lab|PinnedRcsMemory|NativeRcsGgtt|Run002Rcs' \
  "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"; then
  echo "unexpected non-BCS0 target in staged Jamfile" >&2
  exit 1
fi
printf 'CP37D_BCS0_SELECTOR=PASS\n' >"$os/.cp37d-bcs0-selector"
printf 'CP37D_BCS0_SELECTOR=PASS\n'
