#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
os=$(cd "${1:?pass disposable RenkuOS source tree}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
parent="$os/src/add-ons/kernel/generic"
dst="$parent/n150_offscreen_review"
test ! -e "$dst"
bash "$src/boot/stage.sh" "$os"
mkdir "$dst"
cp "$src"/*.h "$src"/{PinnedCopyMemory,CopyJob,BcsDispatch,BcsContext,BcsPollingBinding,PpgttAddressSpace,IdentityDmaOwner,GgttReservation,PinnedRcsMemory,VtdRegisterLease,VtdPredecessor}.cpp "$dst/"
cp "$src"/render/{BufferLabAbi.h,BufferLabVertex.h,RenderMediaAbi.h,RenderAbi.h,BufferLabDriver.cpp,buffer-lab-smoke.cpp,n150-render-client.cpp,N150-Render.PackageInfo} "$dst/"
# The non-desktop render driver also parses the private IDR API. Keep
# only the fd interface and parser here. No VCS owner is activated.
cp "$src"/render/{RenderMediaSession,RenderVideoEngine,RenderMediaVld,RenderAvcIdr,RenderAvcMfx}.h "$dst/"
mkdir "$dst/rcs"
cp "$src"/rcs/{RcsStage.cpp,RcsStage.h,RcsContext.cpp,RcsContext.h,RcsDrawGenerated.h,LICENSE-MIT-Intel.txt,LICENSE.MIT} "$dst/rcs/"
cp "$src"/kernel/{Jamfile,Run002Module.cpp,Run002Probe.h,Run002Report.h,ProbeDmar.h,Run002ReportDriver.cpp,ProbePolicy.h,n150-report.cpp,n150-candidate-report.cpp,Run002Rcs.cpp,NativePinProof.h,NativePinProof.cpp,NativeGpuMmio.h,NativeGpuMmio.cpp,BcsDeviceState.h,NativeCopyStage.h,NativeCopyStage.cpp,NativeCopyController.h,NativeCopyController.cpp,NativeCopySession.cpp,NativeCopySession.h,NativeIdentityBackend.cpp,NativeIdentityBackend.h,NativeVtdOwner.h,NativeVtdOwner.cpp,NativeVtdImage.h,NativeVtdImage.cpp,NativeTranslatedDma.h,NativeTranslatedDma.cpp,BootReservationCheck.h,NativeEngineTopology.h,NativeEngineTopology.cpp,CandidateEngineOwner.h,CandidateEngineOwner.cpp,CandidateBootProfile.h,CandidateBootExercise.cpp,CandidateVendorProfile.cpp,CandidatePlatformContract.h,CandidateReportState.h,FirstFailure.h,PlatformEvidence.h,NativeRenderService.h,RenderTransaction.h,NativeRenderService.cpp,NativeRenderDriver.cpp,NativeEnginePark.h,NativeEnginePark.cpp,Platform46d4.cpp,Qualified46d4.h,NativeForcewake.h,NativeForcewake.cpp,NativeCache.h,NativeCache.cpp,CachePolicyEvidence.h,CachePolicyReportState.h,PlatformReportAccess.h,NativeCachePolicy.cpp,NativeCachePolicy.h,PinnedAddressSpace.cpp,PinnedAddressSpace.h,NativeRcsGgtt.cpp,NativeRcsGgtt.h} "$src/acpi/Run002DmarSnapshot.h" "$dst/"
cp "$src"/kernel/{CandidateBootLifecycle,NativeMmioPage}.h "$dst/"
cp "$src/pci/NativePciLease.h" "$src"/acpi/{VtdAmlFence.h,NativeAmlVtd.h} "$dst/"
cp "$src"/owner/{ScanoutGate.h,GgttGate.h,NativeDisplayOwner.h,NativeDisplayOwner.cpp,DisplayOwnerState.h,NativeScanout.cpp,NativeScanout.h,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h,CandidateContractGate.h} "$dst/"
cp "$src/../../headers/private/graphics/intel_extreme/N150Layout.h" "$dst/"
printf '\nSubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;\n' >>"$parent/Jamfile"
