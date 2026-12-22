#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Single documented CP37-D BCS0 staging command; every mutation targets only
# a disposable checkout at the pinned RenkuOS SHA.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
run=$(cd "$self/.." && pwd)
repo=$(cd "$self/../../.." && pwd)
os=$(cd "${1:?usage: stage-bcs0.sh DISPOSABLE_RENKUOS_CHECKOUT}" && pwd)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
test -z "$(git -C "$os" status --porcelain)"
test ! -e "$os/.cp37d-bcs0-stage"

bash "$self/stage-source-bcs0.sh" "$os"
# The source helper must have created the module Jamfile before image staging.
test -s "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"
bash "$run/kernel/stage-image-bcs0.sh" "$os"
# Candidate display cloning happens only after project source/N150Panel.inc
# is present and the minimal image declaration has been staged.
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme/N150Panel.inc"
bash "$run/owner/stage-display-candidate.sh" "$os"
test -s "$os/src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate/N150Panel.inc"
bash "$run/owner/select-candidate-bcs0-live.sh" "$os"

# Final source and declaration membership checks, before any build is allowed.
test "$(grep -Fxc 'SubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;' "$os/src/add-ons/kernel/generic/Jamfile")" -eq 1
test -s "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarProvider.inc"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/Run002DmarSnapshot.h"
test -s "$os/src/add-ons/kernel/bus_managers/acpi/VtdAmlHooks.inc"
test -s "$os/src/add-ons/kernel/bus_managers/pci/Run002DmarSnapshot.h"
test -s "$os/src/add-ons/kernel/bus_managers/pci/NativePciLease.inc"
test -s "$os/.cp37d-bcs0-selector"
test -s "$os/.cp37d-bcs0-image-stage"

if grep -Eq 'NativeRenderService|NativeRenderDriver|PinnedRcsMemory|NativeRcsGgtt|Run002Rcs|BufferLabDriver|n150_render|n150_buffer_lab' \
	"$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"; then
	echo 'forbidden target in BCS0 module' >&2
	exit 1
else
	test "$?" -eq 1
fi
test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"

cat >"$os/.cp37d-bcs0-stage" <<EOF
CP37D_BCS0_STAGE=1
RENKUOS_SOURCE=$pin
IMAGE_TARGET=@minimum-anyboot
IMAGE_LABEL=N150CandidateLab
OWNER=CandidateBootExercise
SECONDARY_RENDER_OWNER=excluded
RCS=excluded
BUFFERLAB=excluded
EOF
printf 'CP37D_BCS0_STAGING=PASS\nRENKUOS_SOURCE=%s\n' "$pin"
