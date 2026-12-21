#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# CP37-D: stage a disposable, BCS0-only minimum-anyboot tree.
# Never touch the installed RenkuOS, firmware, stock RC2 release or main branch.
set -euo pipefail

self=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$self/../../.." && pwd)
os=$(cd "${1:?usage: stage-bcs0.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test -z "$(git -C "$os" status --porcelain)"
test ! -e "$os/.cp37d-bcs0-stage"
test ! -e "$os/build/jam/UserBuildConfig"
test ! -e "$os/src/add-ons/kernel/generic/n150_offscreen_review"
test ! -e "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate"
test ! -e "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarProvider.inc"

src="$repo/experiments/run002"
mkdir -p "$os/out-cp37d"
cp -r "$repo/src" "$repo/headers" "$os/"

# Apply only the EFI inventory handoff and ACPI DMAR/MCFG provider.
# In particular, do NOT call boot/stage.sh: it also applies the deferred
# app_server renderer patch and copies its consumer into the source tree.
git -C "$os" apply --check --whitespace=error-all "$src/boot/renku-efi-inventory.patch"
git -C "$os" apply --whitespace=error-all "$src/boot/renku-efi-inventory.patch"
git -C "$os" apply --check --whitespace=error-all "$src/acpi/dmar-provider.patch"
git -C "$os" apply --whitespace=error-all "$src/acpi/dmar-provider.patch"
acpi="$os/src/add-ons/kernel/bus_managers/acpi"
cp "$src/acpi/Provider.inc" "$acpi/Run002DmarProvider.inc"
cp "$src/acpi/Run002DmarSnapshot.h" "$acpi/Run002DmarSnapshot.h"

# These pinned helpers stage only the hardware admission/ownership path.
bash "$src/pci/stage-pci-lease.sh" "$os"
bash "$src/acpi/stage-vtd-aml.sh" "$os"
bash "$src/owner/stage-display-candidate.sh" "$os"

# Stage the BCS0 module under its stable module path. RCS, renderer, media,
# PPGTT address-space service, buffer lab and user render client are omitted.
parent="$os/src/add-ons/kernel/generic"
dst="$parent/n150_offscreen_review"
test ! -e "$dst"
mkdir "$dst"

root_headers=(
  BcsContext.h BcsCsb.h BcsDispatch.h BcsPollingBinding.h BcsRing.h
  CopyCheck.h CopyJob.h CopyPacket.h DmaAdmission.h DmaSession.h DmarLayout.h
  EngineTopology46d4.h GgttPlan.h GgttReservation.h IdentityDmaOwner.h
  MapPinnedPages.h N150DmarProfile.h PinnedCopyMemory.h PrivatePpgtt.h
  ScanoutGgtt.h VtdMapPlan.h VtdPredecessor.h VtdRegisterLease.h
  VtdReservedRange.h VtdSecondLevel.h VtdWalk.h
)
root_sources=(
  BcsContext.cpp BcsDispatch.cpp BcsPollingBinding.cpp CopyJob.cpp
  GgttReservation.cpp IdentityDmaOwner.cpp PinnedCopyMemory.cpp
  VtdPredecessor.cpp VtdRegisterLease.cpp
)
kernel_sources=(
  NativePinProof.h NativePinProof.cpp NativeGpuMmio.h NativeGpuMmio.cpp
  BcsDeviceState.h NativeCopyStage.h NativeCopyStage.cpp
  NativeCopyController.h NativeCopyController.cpp NativeCopySession.h NativeCopySession.cpp
  NativeIdentityBackend.h NativeIdentityBackend.cpp NativeVtdOwner.h NativeVtdOwner.cpp
  NativeVtdImage.h NativeVtdImage.cpp NativeTranslatedDma.h NativeTranslatedDma.cpp
  BootReservationCheck.h NativeEngineTopology.h NativeEngineTopology.cpp
  CandidateEngineOwner.h CandidateEngineOwner.cpp CandidateBootProfile.h
  CandidateBootExercise.cpp CandidateVendorProfile.cpp CandidatePlatformContract.h
  CandidateReportState.h FirstFailure.h PlatformEvidence.h Qualified46d4.h
  NativeEnginePark.h NativeEnginePark.cpp NativeForcewake.h NativeForcewake.cpp
  NativeCache.h NativeCache.cpp NativeCachePolicy.h NativeCachePolicy.cpp
  Platform46d4.cpp Run002Probe.h Run002Report.h ProbeDmar.h ProbePolicy.h
  Run002ReportDriver.cpp Run002Module.bcs0.cpp n150-report.cpp n150-candidate-report.cpp
)
owner_sources=(
  NativeDisplayOwner.h NativeDisplayOwner.cpp DisplayOwnerState.h DisplayPublisher.inc
  NativeScanout.h NativeScanout.cpp CandidateBootExercise.h CandidateBootResult.h
  CandidateContractGate.h
)

for name in "${root_headers[@]}"; do cp "$src/$name" "$dst/"; done
for name in "${root_sources[@]}"; do cp "$src/$name" "$dst/"; done
for name in "${kernel_sources[@]}"; do
  if [[ "$name" == Run002Module.bcs0.cpp ]]; then
    cp "$src/kernel/$name" "$dst/Run002Module.cpp"
  else
    cp "$src/kernel/$name" "$dst/"
  fi
done
for name in "${owner_sources[@]}"; do cp "$src/owner/$name" "$dst/"; done
cp "$src/pci/NativePciLease.h" "$dst/"
cp "$src/acpi/Run002DmarSnapshot.h" "$src/acpi/VtdAmlFence.h" "$src/acpi/NativeAmlVtd.h" "$dst/"
cp "$repo/headers/private/graphics/intel_extreme/N150Layout.h" "$dst/"
cp "$src/kernel/Jamfile.bcs0" "$dst/Jamfile"
printf '\nSubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;\n' >>"$parent/Jamfile"

# Add only the read-only diagnostics and native BCS0 candidate to the
# minimum image. Existing libbe is already part of minimum system libraries.
python3 - "$os" "$src/kernel/live-capture-bcs0.sh" <<'PY'
from pathlib import Path
import re, sys
os=Path(sys.argv[1])
capture=Path(sys.argv[2]).read_text().rstrip()
minimum=os/'build/jam/images/definitions/minimum'
s=minimum.read_text()

def once(pattern, text, replacement, label):
    n=len(re.findall(pattern,text,re.M))
    if n != 1:
        raise SystemExit(f'{label}: expected exactly one anchor, found {n}')
    return re.sub(pattern,replacement,text,count=1,flags=re.M)

s=once(r'^(SYSTEM_BIN = \[ FFilterByBuildFeatures)$',
    s, r'\1\n\tn150-report', 'minimum SYSTEM_BIN')
start=s.index('SYSTEM_ADD_ONS_ACCELERANTS =')
end=s.index('SYSTEM_ADD_ONS_TRANSLATORS',start)
block=s[start:end]
block=once(r'^(\s*)vesa\.accelerant\s*$',
    block, r'\1vesa.accelerant\n\t\tintel_extreme.accelerant\n\t\tintel_extreme_n150.accelerant',
    'minimum accelerant list')
s=s[:start]+block+s[end:]
start=s.index('SYSTEM_ADD_ONS_DRIVERS_GRAPHICS =')
end=s.index('SYSTEM_ADD_ONS_DRIVERS_MIDI',start)
block=s[start:end]
block=once(r'^(\s*)vesa\s*$',
    block, r'\1vesa\n\t\tintel_extreme',
    'minimum graphics driver list')
s=s[:start]+block+s[end:]
boot=os/'data/config/boot/UserBootscript'
boot_text=boot.read_text()
if 'CP37D_BCS0_CAPTURE_BEGIN' in boot_text:
    raise SystemExit('BCS0 capture already staged')
boot.write_text(boot_text.rstrip()+'\n\n'+capture+'\n')
launch=os/'data/launch/user'
launch_text=launch.read_text()
launch_text=once(r'^([ \t]*)launch (/bin/sh ~/config/settings/boot/UserBootscript)\s*$',
    launch_text,r'\1launch \2\n\1on initial_volumes_mounted','user boot launch event')
launch.write_text(launch_text)
minimum.write_text(s)

packages=os/'build/jam/packages/Haiku'
p=packages.read_text()
p=once(r'^(AddFilesToPackage add-ons kernel generic :)\s*$',
    p,r'\1\n\tn150_offscreen_review\n\tn150_display_owner',
    'Haiku generic kernel package')
p=once(r'^(AddDriversToPackage misc :)\s*$',
    p,r'\1\n\t<driver>n150_run002',
    'Haiku misc report driver package')
packages.write_text(p)

config=os/'build/jam/UserBuildConfig'
if config.exists():
    raise SystemExit('UserBuildConfig appeared during staging')
import subprocess
rev=subprocess.check_output(
    ['git','-C',str(os),'describe','--tags','--match=hrev*','--abbrev=1'],
    text=True).strip()
rev=re.sub(r'-g[0-9a-f]*$','',rev).replace('-','+')
if not re.fullmatch(r'hrev[0-9]+(?:\+[0-9]+)?',rev):
    raise SystemExit(f'unexpected RenkuOS revision: {rev}')
image=(Path(sys.argv[2]).parent/'image-config.jam').read_text()
config.write_text(image+f'\nHAIKU_REVISION = "{rev}" ;\nRENKUOS_BUILD = "N150BCS0" ;\n')
PY

# Use the narrow selector only after the base image manifest is complete.
bash "$src/owner/select-candidate-bcs0-live.sh" "$os"

# A machine-readable staging marker is created last; an interrupted stage is
# dirty and must be discarded rather than resumed in place.
cat >"$os/.cp37d-bcs0-stage" <<EOF
CP37D_BCS0_STAGE=1
RENKUOS_SOURCE=$pin
IMAGE_TARGET=@minimum-anyboot
IMAGE_LABEL=N150CandidateLab
SCOPE=BCS0-only
RENDERER=excluded
RCS=excluded
MEDIA_DECODE=excluded
EOF
printf 'CP37D_BCS0_STAGING=PASS\nRENKUOS_SOURCE=%s\n' "$pin"
