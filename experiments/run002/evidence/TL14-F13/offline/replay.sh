#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run only against trusted commits and original receipts. No target execution.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 PYTHONHASHSEED=0
unset PYTHONOPTIMIZE PYTHONPATH
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath -e "${1:?git clone}")
inputs=$(realpath -e "${2:?original downloads}")
out=$(realpath -m "${3:?fresh output directory}")
mode=${4:-both}
case $mode in both|--components-only|--live-only) ;; *) echo "Invalid replay mode" >&2; exit 2 ;; esac
mkdir "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
step() {
    local key=$1
    shift
    if "$@" >"$out/$key.log" 2>&1; then
        printf 'PASS %s\n' "$key"
    else
        printf 'FAIL %s\n' "$key" >&2
        tail -n 12 "$out/$key.log" >&2
        return 1
    fi
}
p() { step "$1" python3 -B "replay/$1.py" "${@:2}"; }
components() {
    local dir=components/native-components
    local build=component-source/experiments/run002/integration
    for line in NATIVE_COMPONENTS=PASS NATIVE_MEDIA_LINK=PASS TARGET_PROGRAMS_EXECUTED=0 IMAGE=EXCLUDED HARDWARE=UNTESTED; do
        grep -Fx "$line" "$dir/BUILD.txt" || return 1
    done
    python3 -B "$build/verify.py" "$dir" rechecked || return 1
    cmp "$dir/OUTPUTS.sha256" rechecked/OUTPUTS.sha256 || return 1
    grep -Fx 'intel/libva=217da1c28336d6a7e9c0c4cb8f1c303968a675f1' "$dir/media/inputs.txt" || return 1
    grep -Fx 'FFmpeg/FFmpeg=a44ab44236a99ae26594fb3e14fe0c956210673d' "$dir/media/inputs.txt" || return 1
    python3 -B "$build/verify-media.py" "$dir/media" --player | tee checked-media.log || return 1
    cmp "$dir/media/verify.txt" checked-media.log
}
if [[ "$mode" != --live-only ]]; then
    step component-identity python3 -B "$here/prepare.py" "$repo" "$inputs" "$tmp" components
    step component-elf components
    step component-edges python3 -B "$here/component-edges.py" components/native-components
fi
if [[ "$mode" != --components-only ]]; then
    live="$inputs/live.zip"
    diag="$inputs/diagnostics.zip"
    iso="$out/RenkuOS-N150-BCS0-Live.iso"
    step identity python3 -B "$here/prepare.py" "$repo" "$inputs" "$tmp" live
    read -r sha rid number attempt < ids
    step readers python3 -B "$here/adapt.py" "$repo" source replay
    p check-run logs/run.json logs/artifacts.json "$diag"
    p verify-live "$live" "$diag" "$sha" "$rid"
    unzip -p "$live" RenkuOS-N150-BCS0-Live.iso >"$iso"
    (cd "$out" && sha256sum RenkuOS-N150-BCS0-Live.iso >ISO.sha256)
    p verify-live-extra "$live" "$diag" "$iso" "$sha" "$rid" "$number" --github logs/run.json logs/artifacts.json
    p test-verify-live-extra replay/verify-live.py
    p check-loader "$iso" "$diag"
    p verify-native "$diag"
    step check-live-closure python3 -B source/experiments/run002/boot/check-live-closure.py "$iso"
    p inspect-image "$iso" "$diag" --source source --keep "$out/extracted"
    p closure "$iso"
    if [[ "$mode" == both ]]; then
        step component-closure python3 -B replay/closure.py "$iso" "$inputs/components.zip"
    fi
    step layout bash replay/layout.sh source
    for check in abi07 linkage literals; do p "$check" "$diag"; done
    p seal "$out/extracted"
    p boot-edges "$out/extracted"
    step switch-controls python3 -B "$here/switch-controls.py" replay "$out/extracted"
    step route python3 -B "$here/route.py" replay "$out/extracted"
    step stores python3 -B "$here/stores.py" replay "$out/extracted"
    step csb14 python3 -B "$here/csb14.py" replay "$out/extracted" --commit "$sha"
    step gt14 python3 -B "$here/gt14.py" replay "$out/extracted"
    step pixels python3 -B "$here/pixels.py" replay "$out/extracted"
    cat "$out/ISO.sha256"
fi
echo "TL14 STATIC REPLAY PASS ($mode). NO GUEST EXECUTION. NO HARDWARE RESULT." | tee "$out/RESULT.txt"
