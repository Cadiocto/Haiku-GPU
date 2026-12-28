#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# CP37-D BCS0/VT-d/DMA qualification. No RCS, renderer, media or app_server tests.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cxx=${CXX:-g++}
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all)

for test in layout run002_copy run002_packet run002_ring run002_dmar \
	run002_dmar_provider run002_vtd_slt run002_engine_topology \
	run002_linear_surface run002_present_window run002_probe run002_probe_dmar \
	run002_dma_admit run002_csb run002_display_fence run002_ggtt \
	run002_scanout_ggtt run002_rotation run002_timer run002_window95; do
	"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
		"tests/$test.cpp" -o "$work/test"
	"$work/test"
	printf 'BCS0_TEST_PASS=%s\n' "$test"
done

"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
	tests/run002_pinned.cpp experiments/run002/PinnedCopyMemory.cpp -o "$work/pinned"
"$work/pinned"
"$cxx" "${flags[@]}" tests/run002_dispatch.cpp experiments/run002/BcsDispatch.cpp -o "$work/dispatch"
"$work/dispatch"
"$cxx" "${flags[@]}" -U__SSE2__ tests/run002_rotation.cpp -o "$work/scalar-rotation"
"$work/scalar-rotation"
"$cxx" "${flags[@]}" -pthread -Itests/run002-mock -Iexperiments/run002 \
	tests/run002_job.cpp experiments/run002/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp -o "$work/job"
"$work/job"
python3 -B tests/run002_report_v3.py

"$cxx" "${flags[@]}" -Itests/run002-mmio-mock -Iexperiments/run002 \
	-Iexperiments/run002/owner -Iexperiments/run002/kernel tests/run002_wait_clock.cpp \
	experiments/run002/kernel/{NativeForcewake,NativeEnginePark}.cpp \
	experiments/run002/VtdRegisterLease.cpp -o "$work/wait-clock"
"$work/wait-clock"

for suite in 'identity_owner IdentityDmaOwner' 'ggtt_reservation GgttReservation'; do
	read -r test source <<< "$suite"
	"$cxx" "${flags[@]}" "tests/run002_$test.cpp" "experiments/run002/$source.cpp" -o "$work/reservation"
	"$work/reservation"
done

"$cxx" "${flags[@]}" tests/run002_bcs_context.cpp experiments/run002/BcsContext.cpp -o "$work/bcs-context"
"$work/bcs-context"
"$cxx" "${flags[@]}" -Itests/run002-mmio-mock -Iexperiments/run002 \
	tests/run002_native_mmio.cpp experiments/run002/{GgttReservation,BcsPollingBinding,kernel/NativeGpuMmio,kernel/NativeForcewake,kernel/NativeCachePolicy}.cpp \
	-o "$work/native-mmio"
"$work/native-mmio"
"$cxx" "${flags[@]}" -Itests/run002-mmio-mock -Iexperiments/run002 \
	-Iexperiments/run002/owner -Iexperiments/run002/kernel \
	tests/run002_native_engine_park.cpp experiments/run002/kernel/NativeEnginePark.cpp \
	-o "$work/native-engine-park"
"$work/native-engine-park"
"$cxx" "${flags[@]}" tests/run002_bcs_binding.cpp experiments/run002/BcsPollingBinding.cpp -o "$work/bcs-binding"
"$work/bcs-binding"
"$cxx" "${flags[@]}" tests/run002_pci_lease.cpp -o "$work/pci-lease"
"$work/pci-lease"
"$cxx" "${flags[@]}" -Itests/run002-mmio-mock -Iexperiments/run002 \
	-Iheaders/private/graphics/intel_extreme tests/run002_native_scanout.cpp \
	experiments/run002/owner/NativeScanout.cpp -o "$work/native-scanout"
"$work/native-scanout"
bash tests/run002-panel/run.sh
python3 -B tests/run002_live_closure.py
python3 -B tests/run002_native_stack_test.py
python3 -B tests/run002-handoff/run.py
"$cxx" "${flags[@]}" -pthread -Iexperiments/run002/boot -Iexperiments/run002/owner \
	tests/run002_va_owner.cpp -o "$work/va-owner"
"$work/va-owner"
bash tests/run002-gop/run.sh
bash tests/run002-report-tl01/check.sh
bash tests/run002-policy-pair/check.sh
"$cxx" "${flags[@]}" tests/run002_aml_vtd.cpp -o "$work/aml-vtd"
"$work/aml-vtd"
"$cxx" "${flags[@]}" tests/run002_candidate_status.cpp -o "$work/candidate-status"
"$work/candidate-status"
"$cxx" "${flags[@]}" -Iexperiments/run002 -Iexperiments/run002/owner \
	tests/run002_qualified_46d4.cpp -o "$work/qualified46d4"
"$work/qualified46d4"
"$cxx" "${flags[@]}" -Iexperiments/run002 \
	tests/run002_bcs_cache_policy.cpp -o "$work/bcs-cache-policy"
"$work/bcs-cache-policy"
"$cxx" "${flags[@]}" -Itests/run002-mmio-mock -Iexperiments/run002 \
	tests/run002_native_cache_policy.cpp experiments/run002/kernel/NativeCachePolicy.cpp \
	-o "$work/native-cache-policy"
"$work/native-cache-policy"
"$cxx" "${flags[@]}" -Itests/run002-mock -Itests/run002-mmio-mock \
	-Itests/run002-vtd-native -Iexperiments/run002 -Iexperiments/run002/owner -Iexperiments/run002/kernel \
	tests/run002_native_cache_policy_handoff.cpp -o "$work/cache-policy-handoff"
"$work/cache-policy-handoff"
"$cxx" "${flags[@]}" -Iexperiments/run002/kernel \
	tests/run002_platform_report_access.cpp -o "$work/platform-report-access"
"$work/platform-report-access"
python3 -B tests/run002_platform_provider_v4.py
"$cxx" "${flags[@]}" tests/run002_blt_rect.cpp -o "$work/blt-rect"
"$work/blt-rect"
"$cxx" "${flags[@]}" tests/run002_large_blt.cpp -o "$work/large-blt"
"$work/large-blt"
"$cxx" "${flags[@]}" tests/run002_frame_ring.cpp experiments/run002/FrameRing.cpp -o "$work/frame-ring"
"$work/frame-ring"

python3 -B tests/run002_candidate_ledger.py
python3 -B tests/run002_candidate_ledger_r17.py
"$cxx" "${flags[@]}" tests/run002_platform_evidence.cpp -o "$work/platform-evidence"
"$work/platform-evidence"
"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
	-Iexperiments/run002/owner -Iexperiments/run002/kernel \
	tests/run002_cp37_report_state.cpp -o "$work/cp37-report-state"
"$work/cp37-report-state"
"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
	tests/run002_session_failure.cpp -o "$work/session-failure"
"$work/session-failure"
python3 -B tests/run002_report_cli.py
"$cxx" "${flags[@]}" -Iexperiments/run002/kernel -Iexperiments/run002/owner \
	tests/run002_report_contract.cpp -o "$work/report-contract"
"$work/report-contract"
python3 -B tests/run002_guest_report_bcs0.py
"$cxx" "${flags[@]}" -Iexperiments/run002/kernel \
	tests/run002_candidate_lifecycle.cpp -o "$work/candidate-lifecycle"
"$work/candidate-lifecycle"
"$cxx" "${flags[@]}" -Iexperiments/run002/kernel -Iexperiments/run002/owner \
	tests/run002_report_process.cpp -o "$work/report-process"
python3 -B tests/run002_report_process.py "$work/report-process"

"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
	tests/run002_vtd_image.cpp experiments/run002/kernel/NativeVtdImage.cpp -o "$work/vtd-image"
"$work/vtd-image"
"$cxx" "${flags[@]}" -Itests/run002-mock -Iexperiments/run002 \
	tests/run002_vtd_runs.cpp experiments/run002/kernel/NativeVtdImage.cpp -o "$work/vtd-runs"
"$work/vtd-runs"
"$cxx" "${flags[@]}" tests/run002_vtd_register.cpp experiments/run002/VtdRegisterLease.cpp -o "$work/vtd-register"
"$work/vtd-register"
"$cxx" "${flags[@]}" tests/run002_vtd_switch.cpp experiments/run002/VtdRegisterLease.cpp -o "$work/vtd-switch"
"$work/vtd-switch"
"$cxx" "${flags[@]}" tests/run002_vtd_aw.cpp experiments/run002/VtdPredecessor.cpp -o "$work/vtd-aw"
"$work/vtd-aw"
bash tests/run002-vtd-native/check.sh --with-joined
python3 -B tests/run002-vtd-native/check-capture-refs.py >"$work/capture-refs.log" 2>&1 || { cat "$work/capture-refs.log"; exit 1; }
tail -n 1 "$work/capture-refs.log"
"$cxx" "${flags[@]}" tests/run002_vtd_predecessor.cpp experiments/run002/VtdPredecessor.cpp -o "$work/vtd-predecessor"
"$work/vtd-predecessor"
"$cxx" "${flags[@]}" tests/run002_vtd_reserve.cpp -o "$work/vtd-reserve"
"$work/vtd-reserve"

python3 -W error::SyntaxWarning -B tests/run002_bcs0_contract.py
python3 -W error::SyntaxWarning -B tests/run002_probe_stack_contract.py
# Compare the pre-fix module with both fixed translation units under host stubs.
# This executes the actual probe callback and records GCC -fstack-usage data.
probe_base=43a09ab4df7f9adf9d76eacb4461dc249a09bc44
mkdir -p "$work/probe-stack-old"
git archive "$probe_base" | tar -x -C "$work/probe-stack-old"
bash tests/run002-probe-stack/check-probe.sh "$work/probe-stack-old" "$PWD"
bash tests/run002-probe-stack/check-diagnostic-opens.sh
python3 -W error::SyntaxWarning -B tests/run002-probe-stack/check-route.py
bash tests/run002-m2-live/check.sh
bash tests/run002-m2-live/check.sh --tl17
bash tests/run002-tl17/check-cpu.sh
printf 'CP37D_BCS0_HOST_QUALIFICATION=PASS\n'
