#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# CP37-D source-only staging. No Live image, renderer patch or installed OS.
set -euo pipefail

self=$(cd "$(dirname "$0")" && pwd)
run=$(cd "$self/.." && pwd)
repo=$(cd "$self/../../.." && pwd)
os=$(cd "${1:?usage: stage-source-bcs0.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d

if [[ -n "${GITHUB_REF:-}" && "$GITHUB_REF" != "refs/heads/fix/intel-extreme-n150" ]]; then
	echo "refused: only fix/intel-extreme-n150 may stage CP37-D" >&2
	exit 1
fi
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test -z "$(git -C "$os" status --porcelain)"
for marker in .cp37d-bcs0-source-ready .cp37d-bcs0-image-stage \
	.cp37d-bcs0-selector .cp37d-bcs0-stage; do
	test ! -e "$os/$marker"
done
test ! -e "$os/src/add-ons/kernel/generic/n150_offscreen_review"
test ! -e "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate"
test ! -e "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarProvider.inc"
test ! -e "$os/src/add-ons/kernel/bus_managers/pci/NativePciLease.inc"

# Pin both producers to the project checkout, independently of the OS pin.
# Only the disposable BCS0 source copies receive the definition.
source_sha=$(git -C "$repo" rev-parse --verify 'HEAD^{commit}')
[[ "$source_sha" =~ ^[0-9a-f]{40}$ ]]
test "${GITHUB_SHA:-$source_sha}" = "$source_sha"
test -z "$(git -C "$repo" status --porcelain --untracked-files=all -- experiments/run002 src headers)"

# 1–3. Copy project source and headers into the disposable pinned checkout.
cp -r "$repo/src" "$repo/headers" "$os/"
python3 -B "$run/boot/instrument-fs-shell-host-path.py" "$os"
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme/N150Panel.inc"
test -s "$os/headers/private/graphics/intel_extreme/N150Layout.h"

# 4. Typed EFI provenance and exact-PFN VM claims. Never invoke
# boot/stage.sh: it also applies the unrelated app_server renderer patch.
git -C "$os" apply --check --whitespace=error-all "$run/boot/renku-efi-inventory.patch"
git -C "$os" apply --whitespace=error-all "$run/boot/renku-efi-inventory.patch"
# Exact upstream-file fingerprints immediately before applying VM ownership patch.
printf 'CP37D_VM_TARGET_SHA256\\n'
sha256sum "$os/headers/private/kernel/vm/vm_types.h" "$os/headers/private/kernel/vm/vm_page.h" "$os/src/system/kernel/vm/vm_page.cpp"
printf 'CP37D_VM_TYPES_CONTEXT\\n'
sed -n '145,216p' "$os/headers/private/kernel/vm/vm_types.h"
printf 'CP37D_VM_PAGE_CONTEXT\\n'
sed -n '1358,1378p;1504,1523p;1552,1570p;2657,2673p' "$os/src/system/kernel/vm/vm_page.cpp"
# Apply the reviewed VM changes through exact, unique pinned-source anchors.
python3 -B "$run/boot/apply-renku-vm-page-claim.py" "$os"

# The gate must be present in the kernel, before the stock console
# creates its first alias. The driver has no fallback to a guessed epoch.
python3 -B "$run/boot/apply-renku-gop.py" "$os"
python3 -B "$run/boot/apply-renku-handoff.py" "$os"
cmp "$run/owner/ScanoutGate.h" "$os/headers/private/kernel/ScanoutGate.h"

# 5–6. Assemble the single BCS0 module before any image staging.
parent="$os/src/add-ons/kernel/generic"
dst="$parent/n150_offscreen_review"
mkdir "$dst"
# CLI-only CPU reference paths. No extra module, driver or screen owner.
mkdir "$dst/gmmlib"
cp "$run/media/gmmlib/LinearSurface.h" "$dst/gmmlib/"
cp "$run/media/Run002YuvDisplay.h" "$run/app_server/Run002StageTile.h" "$dst/"
cp "$run/kernel/CandidateCpuScene.h" "$run/kernel/CandidateFrameScene.h" "$run/LargeBlt.h" "$dst/"

root_headers=(
	BcsContext.h BcsCsb.h BcsDispatch.h BcsPollingBinding.h BcsRing.h
	CopyCheck.h CopyJob.h CopyPacket.h DmaAdmission.h DmaSession.h DmarLayout.h
	EngineTopology46d4.h GgttPlan.h GgttReservation.h IdentityDmaOwner.h
	MapPinnedPages.h N150DmarProfile.h PinnedCopyMemory.h PrivatePpgtt.h
	ScanoutGgtt.h TransitionClock.h VtdMapPlan.h VtdPredecessor.h VtdRegisterLease.h
	VtdReservedRange.h VtdSecondLevel.h VtdWalk.h
)
root_sources=(
	BcsContext.cpp BcsDispatch.cpp BcsPollingBinding.cpp CopyJob.cpp
	GgttReservation.cpp IdentityDmaOwner.cpp PinnedCopyMemory.cpp
	VtdPredecessor.cpp VtdRegisterLease.cpp
)
kernel_files=(
	NativePinProof.h NativePinProof.cpp NativeGpuMmio.h NativeGpuMmio.cpp
	BcsDeviceState.h NativeCopyStage.h NativeCopyStage.cpp
	NativeCopyController.h NativeCopyController.cpp NativeCopySession.h NativeCopySession.cpp
	NativeIdentityBackend.h NativeIdentityBackend.cpp NativeVtdOwner.h NativeVtdOwner.cpp
	NativeVtdImage.h NativeVtdImage.cpp NativeTranslatedDma.h NativeTranslatedDma.cpp
	BootReservationCheck.h NativeEngineTopology.h NativeEngineTopology.cpp
	CandidateEngineOwner.h CandidateEngineOwner.cpp CandidateBootProfile.h CandidateBootLifecycle.h
	CandidateBootExercise.cpp CandidateVendorProfile.cpp CandidatePlatformContract.h
	CandidateM2.h CandidateM2Module.h CandidateM2.cpp RenderTransaction.h
	CandidateReportState.h FirstFailure.h PlatformEvidence.h Qualified46d4.h
	NativeEnginePark.h NativeEnginePark.cpp NativeMmioPage.h NativeForcewake.h NativeForcewake.cpp
	NativeCache.h NativeCache.cpp CachePolicyEvidence.h CachePolicyReportState.h PlatformReportAccess.h NativeCachePolicy.h NativeCachePolicy.cpp
	Platform46d4.cpp Run002Probe.h Run002Report.h ProbeDmar.h ProbePolicy.h
	Run002ReportDriver.cpp Run002Module.bcs0.cpp n150-report.cpp n150-candidate-report.cpp
)
owner_files=(
	ScanoutGate.h GgttGate.h NativeDisplayOwner.h NativeDisplayOwner.cpp DisplayOwnerState.h DisplayPublisher.inc
	NativeScanout.h NativeScanout.cpp CandidateBootExercise.h CandidateBootResult.h CandidateSubmission.h
	CandidateContractGate.h
)

for name in "${root_headers[@]}"; do cp "$run/$name" "$dst/"; done
for name in "${root_sources[@]}"; do cp "$run/$name" "$dst/"; done
for name in "${kernel_files[@]}"; do
	if [[ "$name" == Run002Module.bcs0.cpp ]]; then
		cp "$run/kernel/$name" "$dst/Run002Module.cpp"
	else
		cp "$run/kernel/$name" "$dst/"
	fi
done
# Select exactly one serial offscreen exercise. M1 remains a host control.
for unit in CandidateBootExercise.cpp Run002Module.cpp Run002ReportDriver.cpp n150-candidate-report.cpp; do
	sed -i '1i#define N150_M2_LIVE 1' "$dst/$unit"
	test "$(grep -Fxc '#define N150_M2_LIVE 1' "$dst/$unit")" -eq 1
done
for unit in CandidateM2.cpp CandidateVendorProfile.cpp CandidateBootExercise.cpp Run002Module.cpp Run002ReportDriver.cpp n150-candidate-report.cpp; do
	sed -i '1i#define N150_TL17_LIVE 1' "$dst/$unit"
done
printf 'BCS0_BOOT_PROFILE=TL17_M2_BATCH4\n'
for unit in CandidateBootExercise.cpp n150-candidate-report.cpp; do
	sed -i "1i#define N150_TRACE_BUILD \"$source_sha\"" "$dst/$unit"
done
printf 'BCS0_TRACE_BUILD=%s\n' "$source_sha"
for name in "${owner_files[@]}"; do cp "$run/owner/$name" "$dst/"; done
cp "$run/pci/NativePciLease.h" "$dst/"
cp "$run/acpi/Run002DmarSnapshot.h" "$run/acpi/VtdAmlFence.h" "$run/acpi/NativeAmlVtd.h" "$dst/"
cp "$repo/headers/private/graphics/intel_extreme/N150Layout.h" "$dst/"
cp "$run/kernel/Jamfile.bcs0" "$dst/Jamfile"

python3 - "$parent/Jamfile" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_text()
needle="SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;"
if needle in s:
    raise SystemExit("duplicate BCS0 SubInclude refused")
p.write_text(s.rstrip()+"\n"+needle+"\n")
PY
test "$(grep -Fxc 'SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;' "$parent/Jamfile")" -eq 1

# 7–8. Required ACPI files must exist before the DMAR/MCFG source patch.
acpi="$os/src/add-ons/kernel/bus_managers/acpi"
cp "$run/acpi/Provider.inc" "$acpi/Run002DmarProvider.inc"
cp "$run/acpi/Run002DmarSnapshot.h" "$acpi/Run002DmarSnapshot.h"
test -s "$acpi/Run002DmarProvider.inc"
test -s "$acpi/Run002DmarSnapshot.h"

# 9. The patch is applied exactly once to this clean, pinned tree.
git -C "$os" apply --check --whitespace=error-all "$run/acpi/dmar-provider.patch"
git -C "$os" apply --whitespace=error-all "$run/acpi/dmar-provider.patch"

# 10–12. PCI lease first; prove its DMAR header; then VT-d AML hooks.
bash "$run/pci/stage-pci-lease.sh" "$os"
pci="$os/src/add-ons/kernel/bus_managers/pci"
test -s "$pci/NativePciLease.inc"
test -s "$pci/Run002DmarSnapshot.h"
cmp "$acpi/Run002DmarSnapshot.h" "$pci/Run002DmarSnapshot.h"
bash "$run/acpi/stage-vtd-aml.sh" "$os"
test -s "$acpi/Run002DmarProvider.inc"
test -s "$acpi/VtdAmlHooks.inc"
test -s "$acpi/NativeAmlVtd.h"

# Postconditions for the only generic kernel add-on in the BCS0 profile.
test -s "$dst/Jamfile"
test -s "$dst/Run002Module.cpp"
if grep -Eq 'NativeRenderService|NativeRenderDriver|n150_render|n150-render-client|PinnedRcsMemory|NativeRcsGgtt|Run002Rcs|BufferLabDriver' "$dst/Jamfile"; then
	echo 'forbidden target in BCS0 module' >&2
	exit 1
else
	test "$?" -eq 1
fi
test "$(grep -Fxc 'SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;' "$parent/Jamfile")" -eq 1

cat >"$os/.cp37d-bcs0-source-ready" <<EOF
CP37D_BCS0_SOURCE_READY=1
RENKUOS_SOURCE=$pin
BCS0_MODULE=n150_offscreen_review
DMAR_PROVIDER=staged
PCI_LEASE=staged
VTD_AML=staged
RENDERER=excluded
RCS=excluded
EOF
printf 'CP37D_BCS0_SOURCE_STAGING=PASS\nRENKUOS_SOURCE=%s\n' "$pin"
