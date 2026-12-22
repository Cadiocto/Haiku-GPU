#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Select only the N150 candidate in the disposable CP37-D BCS0 Live tree.
set -euo pipefail
os=$(cd "${1:?usage: select-candidate-bcs0-live.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
self=$(cd "$(dirname "$0")" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test -s "$os/.cp37d-bcs0-source-ready"
test -s "$os/.cp37d-bcs0-image-stage"
test ! -e "$os/.cp37d-bcs0-selector"
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme/N150Panel.inc"
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/N150Panel.inc"
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/DisplayPublisher.inc"
test -s "$os/src/add-ons/kernel/bus_managers/pci/NativePciLease.inc"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarProvider.inc"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarSnapshot.h"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/VtdAmlHooks.inc"
test -s "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"
test -s "$os/src/add-ons/kernel/generic/n150_offscreen_review/Run002Module.cpp"
test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"

boot="$os/data/config/boot/UserBootscript"
minimum="$os/build/jam/images/definitions/minimum"
packages="$os/build/jam/packages/Haiku"
config="$os/build/jam/UserBuildConfig"
capture="$self/../kernel/live-capture-bcs0.sh"

python3 - "$boot" "$capture" "$minimum" "$packages" "$config" <<'PY'
from pathlib import Path
import re,sys
boot,capture,minimum,packages,config=(Path(x).read_text() for x in sys.argv[1:])
block=capture.rstrip()
if boot.count(block)!=1:
    raise SystemExit("refused: canonical BCS0 read-only capture must occur exactly once")
if not block.startswith("# CP37D_BCS0_CAPTURE_BEGIN") or not block.endswith("# CP37D_BCS0_CAPTURE_END"):
    raise SystemExit("capture markers are invalid")
for forbidden in ("CandidateBootExercise","start_once","NativeRender","Rcs","n150-render","BufferLab"):
    if forbidden in block:
        raise SystemExit(f"non-read-only or unrelated capture reference: {forbidden}")
for required in ("/system/bin/n150-report","/system/bin/n150-candidate-report","capture=complete"):
    if required not in block:
        raise SystemExit(f"capture utility or completion marker missing: {required}")

if config.count('HAIKU_IMAGE_LABEL = "N150CandidateLab" ;')!=1:
    raise SystemExit("image must use exact N150CandidateLab label exactly once")

start=minimum.index("SYSTEM_ADD_ONS_DRIVERS_GRAPHICS =")
end=minimum.index("SYSTEM_ADD_ONS_DRIVERS_MIDI",start)
section=minimum[start:end]
matches=list(re.finditer(r"(?m)^([ \t]*)intel_extreme[ \t]*$",section))
if len(matches)!=1:
    raise SystemExit(f"expected exactly one stock placeholder to replace, found {len(matches)}")
section=section[:matches[0].start()]+matches[0].group(1)+"intel_extreme_n150_candidate"+section[matches[0].end():]
if len(re.findall(r"(?m)^[ \t]*intel_extreme_n150_candidate[ \t]*$",section))!=1:
    raise SystemExit("candidate kernel owner must be selected exactly once")
if re.search(r"(?m)^[ \t]*intel_extreme[ \t]*$",section):
    raise SystemExit("stock Intel kernel owner must not coexist in Live image")
minimum=minimum[:start]+section+minimum[end:]

# Keep both frozen RC2 accelerants and both read-only diagnostic utilities.
for name in ("intel_extreme.accelerant","intel_extreme_n150.accelerant",
             "n150-report","n150-candidate-report"):
    if len(re.findall(r"(?m)^[ \t]*"+re.escape(name)+r"[ \t]*$",minimum))!=1:
        raise SystemExit(f"required minimum image member missing/duplicated: {name}")
server_start=minimum.index("SYSTEM_SERVERS =")
server_end=minimum.index("\n]",server_start)
if not re.search(r"(?m)^\s*app_server\s*$",minimum[server_start:server_end]):
    raise SystemExit("stock pinned app_server was removed")

for name in ("n150_offscreen_review","n150_display_owner","n150_platform_46d4_contract"):
    if len(re.findall(r"(?m)^[ \t]*"+re.escape(name)+r"[ \t]*$",packages))!=1:
        raise SystemExit(f"required BCS0 package member missing/duplicated: {name}")
if len(re.findall(r"(?m)^[ \t]*<driver>n150_run002[ \t]*$",packages))!=1:
    raise SystemExit("read-only report driver missing/duplicated")
for token in ("n150_render","n150-render-client","n150_buffer_lab","n150-buffer-lab",
              "NativeRenderAdapter","BufferLabDriver","PinnedRcsMemory","NativeRcsGgtt","Run002Rcs"):
    if token in packages:
        raise SystemExit(f"unrelated package target present: {token}")
minimum_path=Path(sys.argv[3])
minimum_path.write_text(minimum)
PY

git -C "$os" apply --unidiff-zero --check "$self/live-boot.patch"
git -C "$os" apply --unidiff-zero "$self/live-boot.patch"

# Verify exact selector/package membership after the patch.
graphics="$os/build/jam/images/definitions/minimum"
section=$(sed -n '/^SYSTEM_ADD_ONS_DRIVERS_GRAPHICS =/,/^SYSTEM_ADD_ONS_DRIVERS_MIDI/p' "$graphics")
test "$(printf '%s\n' "$section" | grep -Ec '^[[:space:]]*intel_extreme_n150_candidate[[:space:]]*$')" -eq 1
if grep -Eq '^[[:space:]]*intel_extreme[[:space:]]*$' <<<"$section"; then exit 1; else test "$?" -eq 1; fi
test "$(grep -Fxc 'HAIKU_IMAGE_LABEL = "N150CandidateLab" ;' "$config")" -eq 1
test "$(grep -Fxc 'SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;' "$os/src/add-ons/kernel/generic/Jamfile")" -eq 1
test "$(grep -Fxc 'SubInclude HAIKU_TOP src add-ons kernel drivers graphics intel_extreme_n150_candidate ;' "$os/src/add-ons/kernel/drivers/graphics/Jamfile")" -eq 1
if grep -Eq 'NativeRenderService|NativeRenderDriver|n150_render|n150-buffer-lab|BufferLabDriver|PinnedRcsMemory|NativeRcsGgtt|Run002Rcs' \
	"$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"; then
	echo 'forbidden target in BCS0 module' >&2
	exit 1
else
	test "$?" -eq 1
fi

printf 'CP37D_BCS0_SELECTOR=PASS\n' >"$os/.cp37d-bcs0-selector"
printf 'CP37D_BCS0_SELECTOR=PASS\n'
