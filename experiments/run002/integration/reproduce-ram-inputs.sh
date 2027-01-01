#!/bin/bash
# SPDX-License-Identifier: MIT
# Restage all desktop variants from the build revision in a fresh source tree.
# No target execution, package assembly or source edits to the supplied clones.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
if [[ $# != 4 && $# != 5 ]]; then
    echo "usage: $0 RENKU_OS LIBVA MESA NEW_OUTPUT_DIRECTORY [COMPONENTS]" >&2
    exit 2
fi
root=$(git rev-parse --show-toplevel)
run=$root/experiments/run002
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
base=$(realpath -e "$1")
N150_TILE_VA=$(realpath -e "$2")
export N150_TILE_VA
mesa=$(realpath -e "$3")
export N150_MESA_TABLES=$mesa/src/intel/vulkan
test "$(git -C "$base" rev-parse HEAD)" = "$pin"
test "$(git -C "$N150_TILE_VA" rev-parse HEAD)" = 217da1c28336d6a7e9c0c4cb8f1c303968a675f1
test "$(git -C "$mesa" rev-parse HEAD)" = 236dab66a36e8976c4774f49ebf828bec17f6df1
git -C "$N150_TILE_VA" diff --quiet HEAD --
git -C "$mesa" diff --quiet HEAD -- src/intel/vulkan
test -z "$(git status --porcelain --untracked-files=all)"
candidate=$(git rev-parse HEAD)
out=$(realpath -m "$4")
[[ "$out" != "$root"/* ]] && test ! -e "$out" && test ! -L "$4" || exit 2
if [[ $# == 5 ]]; then
    artifact=$(realpath -e "$5")
    grep -Fxq "CANDIDATE=$candidate" "$artifact/source.txt"
    grep -Fxq "TREE=$(git rev-parse HEAD^{tree})" "$artifact/source.txt"
fi
cd "$root"
mkdir "$out"
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
os=$tmp/source
git clone -q --local --no-checkout "$base" "$os"
git -C "$os" checkout -q --detach "$pin"
git -C "$os" remote remove origin
test -z "$(git -C "$os" status --porcelain)"
check() {
    local m=$out/$1.sha256
    test "$(wc -l <"$m")" -eq "$2"
    (cd "$os" && sha256sum --strict --quiet -c "$m")
    printf 'REPRODUCED %s entries=%d\n' "$1" "$2"
}
bash "$run/boot/stage-bcs0.sh" "$os"
python3 -B "$run/boot/stage-live-desktop.py" "$os" "$out/desktop.sha256"
python3 -B "$run/app_server/stage-desktop-session.py" "$os" "$out/desktop.sha256"
TL18_PROFILE=1 python3 -B "$run/app_server/stage-desktop-run.py" "$os" "$out/desktop.sha256"
export N150_NATIVE_MESA=1
python3 -B "$run/boot/stage-live-service.py" "$os" "$out/service.sha256" --desktop
python3 -B "$run/boot/stage-rcs-grant.py" "$os"
python3 -B "$run/media/stage-vcs-grant.py" "$os"
python3 -B "$run/integration/stage-private-controls.py" "$os" "$out/controls.sha256"
(cd "$os" && sha256sum src/system/kernel/debug/frame_buffer_console.cpp >"$out/console-source.sha256")
check desktop 32
check service 180
check controls 193
check console-source 1
cp -R "$os/src/servers/app" "$tmp/late"
cp "$out/desktop.sha256" "$out/desktop-bound.sha256"
python3 -B "$run/app_server/stage-bound-compositor.py" "$os" "$out/desktop-bound.sha256" --stage-bound-windows
check desktop-bound 33
mv "$os/src/servers/app" "$tmp/bound"
mv "$tmp/late" "$os/src/servers/app"
cp "$out/desktop.sha256" "$out/desktop-ram.sha256"
python3 -B "$run/app_server/stage-bound-compositor.py" "$os" "$out/desktop-ram.sha256" \
    --stage-bound-windows --ram-panel
python3 -B "$run/owner/stage-ram-publisher.py" "$os" "$out/panel-ram.sha256" --stage-ram-publisher
check desktop-ram 34
check panel-ram 5
cp "$out/desktop-ram.sha256" "$out/desktop-control.sha256"
python3 -B "$run/app_server/stage-ram-control.py" "$os" "$out/desktop-control.sha256" --stage-ram-control
python3 -B "$run/integration/stage-ram-report.py" "$os" >"$out/ram-report-source.sha256"
check desktop-control 36
check ram-report-source 5
git -C "$os" diff --check
python3 -B "$run/app_server/stage-ram-suite.py" "$out/ram-suite" >"$out/ram-suite.sha256"
python3 -B "$run/boot/media/stage-ram-data.py" "$out/ram-data" "$out/ram-suite" "$candidate" >"$out/data.log"
(cd "$out/ram-suite" && sha256sum --strict --quiet -c "$out/ram-suite.sha256")
(cd "$out/ram-data" && tail -n +3 BUILD.txt | sha256sum --strict --quiet -c - && sha256sum * >"$out/ram-data.sha256")
test "$(wc -l <"$out/ram-data.sha256")" -eq 18
printf 'REPRODUCED source=%s manifests=11 GPU=NOT_RUN\n' "$candidate"
if [[ $# == 5 ]]; then
    names=(desktop service controls console-source desktop-bound desktop-ram panel-ram
        desktop-control ram-report-source ram-suite ram-data)
    for name in "${names[@]}"; do
        cmp "$out/$name.sha256" "$artifact/native-desktop/$name.sha256"
    done
    printf 'MATCHED source=%s manifests=%d GPU=NOT_RUN\n' "$candidate" "${#names[@]}"
fi
