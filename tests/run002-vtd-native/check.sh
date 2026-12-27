#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from repo root. Only test headers are generated in the scratch area.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    -I"$tmp/headers/private/kernel" -I"$h" -Itests/run002-mock -I"$base" \
    -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" \
    -I"$base/pci")
"${cxx[@]}" "$h/aml-clock.cpp" "$base/kernel/NativeVtdOwner.cpp" -o "$tmp/aml-clock"
"$tmp/aml-clock"
if [[ ${1:-} == --aml-only ]]; then exit 0; fi
bash tests/run002-panel/run.sh --bridge "$tmp/panel.so"
( cd "$tmp" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
test -s "$tmp/headers/private/kernel/boot/n150_efi_reservations.h"
# Synthetic host build identity, distinct from every staged Live source.
trace_define='-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"'
"${cxx[@]}" "$trace_define" -Dmain=candidate_main -c "$base/kernel/n150-candidate-report.cpp" -o "$tmp/cli.o"
# Keep production source untouched. Interpose a host-only observer on
# broker.write32, so the real dispatch identifies each guarded write.
"${cxx[@]}" -DdispatchBcs=realDispatchBcs -c "$base/BcsDispatch.cpp" -o "$tmp/dispatch.o"
build_flow() {
local vendor="$base/kernel/CandidateVendorProfile.cpp"
if [[ $1 == regression ]]; then
    # Compare against TL05's historical provider, never staged in the ISO.
    sed -e '/^\/\/ One OS-issued exact placement/r tests/run002-vtd-native/tl05-provider.inc' \
        -e '/^\/\/ One OS-issued exact placement/,/^const GgttProvider kWindows=/d' \
        "$vendor" > "$tmp/provider.cpp"
    vendor="$tmp/provider.cpp"
fi
"${cxx[@]}" "$trace_define" "$h/flow.cpp" "$h/report-host.cpp" "$tmp/cli.o" "$tmp/dispatch.o" \
    "$base/kernel/"{NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp \
    "$base/kernel/"{CandidateBootExercise,CandidateEngineOwner,NativeVtdOwner,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,Run002ReportDriver}.cpp \
    "$base/"{VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,CopyJob,BcsContext,GgttReservation,BcsPollingBinding}.cpp \
    "$vendor" "$tmp/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=geteuid -o "$tmp/flow"
}
unset TL13_OWNER105 TL15_CTL TL14_GT TL14_OWNER107 TL13_CLOCK TL13_COLD TL13_WAIT TL11_SUBMIT TL12_RETURN TL12_CAPTURE TL10_RETURN TL09_COLD TL04_JOIN_ONLY TL05_WINDOW_ONLY TL06_VA_ONLY TL06_RECOVERY TL07_SESSION_ONLY TL08_GRANT_CLOCK TL08_GRANT_DRIFT
if [[ ${1:-} == --with-joined || ${1:-} == --va-only || ${1:-} == --return-only || ${1:-} == --submit-only || ${1:-} == --late-only || ${1:-} == --ctl-only ]]; then
    build_flow production
    TL14_OWNER107=1 TL13_OWNER105=1 "$tmp/flow" >"$tmp/owner107.log" 2>&1 || { tail -60 "$tmp/owner107.log"; exit 1; }
    grep "^PASS TL14 75 " "$tmp/owner107.log"
    python3 -B tests/run002-probe-stack/test-route-tl14.py "$tmp/owner107.log"
    python3 -B tests/run002-probe-stack/session-version.py "$tmp/owner107.log" --strict
    TL15_CTL=1 "$tmp/flow" >"$tmp/ctl15.log" 2>&1 || { tail -60 "$tmp/ctl15.log"; exit 1; }
    grep "^PASS TL15 CTL " "$tmp/ctl15.log"
    python3 -B tests/run002-probe-stack/test-reset-origin.py "$tmp/owner107.log" "$tmp/ctl15.log"
    if [[ ${1:-} == --ctl-only ]]; then exit 0; fi
    TL14_GT=1 TL13_OWNER105=1 "$tmp/flow" >"$tmp/gt.log" 2>&1 || { tail -60 "$tmp/gt.log"; exit 1; }
    grep "^PASS TL14 GT 23 " "$tmp/gt.log"
    python3 -B tests/run002-probe-stack/test-gt-origin.py "$tmp/owner107.log" "$tmp/gt.log"
    TL13_WAIT=1 TL13_OWNER105=1 "$tmp/flow" >"$tmp/wait13.log" 2>&1 || { cat "$tmp/wait13.log"; exit 1; }
    python3 -B tests/run002-probe-stack/test-wait-tl13.py "$tmp/wait13.log"
    TL13_COLD=1 TL13_OWNER105=1 "$tmp/flow" >"$tmp/cold13.log" 2>&1 || { cat "$tmp/cold13.log"; exit 1; }
    python3 -B tests/run002-probe-stack/test-cold-tl13.py "$tmp/cold13.log" "$tmp/wait13.log"
    TL13_CLOCK=1 TL13_OWNER105=1 "$tmp/flow" >"$tmp/revoke.log" 2>&1 || { cat "$tmp/revoke.log"; exit 1; }
    grep "^PASS TL13 clock revocation " "$tmp/revoke.log"
    grep "^PASS TL13 EQ stayed pending" "$tmp/revoke.log"
    grep -q 'n150_submission mode=leg_init init_stop=0 stage=admission reason=queue words=0 attempt=0 posted=0 retired=0 ' "$tmp/revoke.log"
    TL13_OWNER105=1 "$tmp/flow" >"$tmp/owner105.log" 2>&1 || { cat "$tmp/owner105.log"; exit 1; }
    grep "^PASS TL13 " "$tmp/owner105.log"
    python3 -B tests/run002-probe-stack/test-route-tl13.py "$tmp/owner105.log"
    if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/owner105.log" "$N150_TL06_LOG.owner105"; fi
    if [[ $1 == --with-joined || $1 == --late-only ]]; then
        rc=0
        TL12_CAPTURE=1 "$tmp/flow" >"$tmp/capture.log" 2>&1 || rc=$?
        if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/capture.log" "$N150_TL06_LOG.capture"; fi
        if (( rc )); then tail -30 "$tmp/capture.log"; exit "$rc"; fi
        grep '^PASS TL12 ' "$tmp/capture.log"
        TL12_RETURN=1 "$tmp/flow" >"$tmp/late.log" 2>&1 || rc=$?
        if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/late.log" "$N150_TL06_LOG.late"; fi
        if (( rc )); then tail -60 "$tmp/late.log"; exit "$rc"; fi
        grep '^PASS TL12 ' "$tmp/late.log"
        python3 -B tests/run002-probe-stack/test-route-tl12.py "$tmp/late.log" "$tmp/capture.log"
        if [[ $1 == --late-only ]]; then exit 0; fi
    fi
    if [[ $1 != --return-only ]]; then
        rc=0
        TL11_SUBMIT=1 "$tmp/flow" >"$tmp/submit.log" 2>&1 || rc=$?
        if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/submit.log" "$N150_TL06_LOG.submit"; fi
        if (( rc )); then tail -60 "$tmp/submit.log"; exit "$rc"; fi
        grep '^PASS TL11 ' "$tmp/submit.log"
        python3 -B "$h/check-submission.py" "$tmp/submit.log"
        if [[ $1 == --submit-only ]]; then exit 0; fi
    fi
    rc=0
    TL10_RETURN=1 "$tmp/flow" >"$tmp/return.log" 2>&1 || rc=$?
    if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/return.log" "$N150_TL06_LOG.return"; fi
    if (( rc )); then tail -60 "$tmp/return.log"; exit "$rc"; fi
    grep '^PASS TL10 ' "$tmp/return.log"
    python3 -B tests/run002-probe-stack/test-route-tl10.py --return "$tmp/return.log"
    python3 -B tests/run002-probe-stack/test-scan4-arithmetic.py
    if [[ $1 == --return-only ]]; then exit 0; fi
    TL09_COLD=1 "$tmp/flow" >"$tmp/cold.log" || { cat "$tmp/cold.log"; exit 1; }
    tail -1 "$tmp/cold.log"
    if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/cold.log" "$N150_TL06_LOG.cold"; fi
    TL08_GRANT_CLOCK=1 "$tmp/flow" >"$tmp/grant.log" || { cat "$tmp/grant.log"; exit 1; }
    grep '^PASS TL08 ' "$tmp/grant.log"
    TL08_GRANT_DRIFT=1 "$tmp/flow" >"$tmp/drift.log" || { cat "$tmp/drift.log"; exit 1; }
    tail -1 "$tmp/drift.log"
    if [[ -n ${N150_TL06_LOG:-} ]]; then cat "$tmp/drift.log" "$tmp/grant.log" >"$N150_TL06_LOG.grant"; fi
    TL07_SESSION_ONLY=1 "$tmp/flow" >"$tmp/session.log" || { cat "$tmp/session.log"; exit 1; }
    tail -1 "$tmp/session.log"
    TL06_VA_ONLY=1 "$tmp/flow" >"$tmp/va.log" || { cat "$tmp/va.log"; exit 1; }
    python3 -B "$h/check-va.py" "$tmp/va.log" || { cat "$tmp/va.log"; exit 1; }
    if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/va.log" "$N150_TL06_LOG"; fi
    TL06_RECOVERY=1 "$tmp/flow" >"$tmp/recovery.log" || { cat "$tmp/recovery.log"; exit 1; }
    if [[ -n ${N150_TL06_LOG:-} ]]; then cp "$tmp/recovery.log" "$N150_TL06_LOG.recovery"; fi
    tail -1 "$tmp/recovery.log"
    cat "$tmp/drift.log" "$tmp/grant.log" >"$tmp/tl08.log"
    python3 -B tests/run002-probe-stack/check-session.py "$tmp/va.log" "$tmp/recovery.log" "$tmp/tl08.log"
    python3 -B tests/run002-probe-stack/test-route-tl07.py "$tmp/va.log" "$tmp/cold.log"
    python3 -B tests/run002-probe-stack/test-route-tl10.py "$tmp/va.log" "$tmp/cold.log"
    if [[ $1 == --va-only ]]; then exit 0; fi
fi
build_flow regression
if [[ ${1:-} == --with-joined ]]; then
    shift
    "$tmp/flow" "$@"
    TL04_JOIN_ONLY=1 "$tmp/flow" >"$tmp/joined.log" || { cat "$tmp/joined.log"; exit 1; }
    python3 -B "$h/check-joined.py" "$tmp/joined.log" || { cat "$tmp/joined.log"; exit 1; }
    if [[ -n ${N150_TL04_LOG:-} ]]; then cp "$tmp/joined.log" "$N150_TL04_LOG"; fi
    TL05_WINDOW_ONLY=1 "$tmp/flow" >"$tmp/windows.log" || { cat "$tmp/windows.log"; exit 1; }
    python3 -B "$h/check-windows.py" "$tmp/windows.log" || { cat "$tmp/windows.log"; exit 1; }
    if [[ -n ${N150_TL05_LOG:-} ]]; then cp "$tmp/windows.log" "$N150_TL05_LOG"; fi
else
    "$tmp/flow" "$@"
fi
