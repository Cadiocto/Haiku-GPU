#!/bin/bash
# SPDX-License-Identifier: MIT
# Compile the actual Live desktop units even if the independent Mesa build
# failed. No packaging, boot, target execution, install or device discovery.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
test "$#" = 2
base=$(cd "$1" && pwd -P)
out=$(realpath -m "$2")
test "$(git -C "$base" rev-parse HEAD)" = "$pin"
test ! -e "$out" && test ! -L "$2" && [[ "$out" != "$base/"* ]] || exit 2
mkdir "$out"
work=$(mktemp -d)
os="$work/source"
finish() {
    local rc=$?
    trap - EXIT
    local cleanup=0
    rm -rf -- "$work" || cleanup=$?
    printf 'DESKTOP_COMPILE_RC=%d\nDESKTOP_CLEANUP_RC=%d\nHW=NOT_RUN\n' "$rc" "$cleanup" >"$out/result.txt"
    if (( rc == 0 )); then rc=$cleanup; fi
    exit "$rc"
}
trap finish EXIT
# Reuse Git objects only. Never copy a changed OS checkout or generated
# components, and never write back through a linked worktree.
git clone -q --local --no-checkout "$base" "$os"
git -C "$os" checkout -q --detach "$pin"
git -C "$os" remote remove origin
test -z "$(git -C "$os" status --porcelain)"
{
    printf 'SOURCE=%s\nRENKUOS=%s\nCOMPILER=%s\n' "$(git -C "$repo" rev-parse HEAD)" "$pin" "$image"
    printf 'PROFILE=N150_DESKTOP_SESSION\nN150_DESKTOP_TILE_FILE=1\nIMAGE=EXCLUDED\nEXECUTION=NOT_RUN\n'
} >"$out/inputs.txt"
run=$repo/experiments/run002
python3 -B "$repo/tests/run002-verified-compositor/elf-part.py" >"$out/ram-elf-part-host.log"
grep -Fxq 'HOST_RAM_ELF_PART=PASS direct=1 refused=9 GPU=NOT_RUN' "$out/ram-elf-part-host.log"
# Test the production package stager in a temporary pinned tree before
# any native work. This does not assemble or boot a Live image.
python3 -B "$run/boot/media/test_suite_live.py" "$os" --ram-profile >"$out/ram-package-host.log"
grep -Fxq 'HOST_SUITE_STAGE=PASS corruption_refused=5 markers_refused=54 target=NOT_RUN RAM=1' "$out/ram-package-host.log"
# The actual staged late profile must preserve CPU pixels and fallback
# on ownership/rotation/allocation errors before native compilation.
SANITIZE=undefined bash "$repo/tests/run002-verified-compositor/check.sh" "$os" --late \
    | tee "$out/verified-late-host.log"
grep -q '^HOST_VERIFIED_COMPOSITOR=PASS .* GPU=NOT_RUN$' "$out/verified-late-host.log"
SANITIZE=undefined bash "$repo/tests/run002-verified-compositor/check.sh" "$os" --bound \
    >"$out/verified-bound-host.log"
grep -Fxq 'HOST_BOUND_WINDOWS=PASS IOCTL=WRAPPED service=MODEL activation=LOCAL_CALL GPU=NOT_RUN' \
    "$out/verified-bound-host.log"
SANITIZE=undefined bash "$repo/tests/run002-verified-compositor/check.sh" "$os" --ram-panel \
    >"$out/ram-card-host.log"
grep -Fxq 'HOST_RAM_CARD=PASS refused_queries=7 controller=MODEL GPU=NOT_RUN' "$out/ram-card-host.log"
SANITIZE=undefined bash "$repo/tests/run002-panel/check-ram-owner.sh" --publisher >"$out/ram-driver-host.log"
test "$(grep -c '^RAM_PUBLISHER ' "$out/ram-driver-host.log")" = 11
SANITIZE=undefined bash "$repo/tests/run002-verified-compositor/check.sh" "$os" --ram-control \
    >"$out/ram-control-host.log"
grep -Fxq 'HOST_RAM_CONTROL=PASS cases=17 app_server=HOST ports=MODEL GPU=NOT_RUN' "$out/ram-control-host.log"
grep -Fxq 'HOST_RAM_FOREIGN=PASS queries=0 starts=0 publishes=0 GPU=NOT_RUN' "$out/ram-control-host.log"
grep -Fxq 'HOST_RAM_SELECTED_QUERY_FAIL=PASS no_fallback=1 GPU=NOT_RUN' "$out/ram-control-host.log"
python3 -B "$repo/tests/run002-iris/check-panel-pages.py" >"$out/iris-panel-pages.log"
grep -Fxq 'IRIS_PANEL_POOL=PASS snapshots=78 old_refusals=8 boundary_refusals=234 max_tables=30 max_inputs=4304 max_outputs=2562 bind=0 GPU=NOT_RUN' "$out/iris-panel-pages.log"
bash "$repo/tests/run002-tl18-desktop/check-retained-window.sh" >"$out/retained-window-host.log"
grep -Fxq 'HOST_RETAINED_MODEL=PASS cases=27 same_window=1 samples=5 rgb_pixels=30720 physical_scanout=UNMEASURED hardware=NOT_RUN' "$out/retained-window-host.log"
SANITIZE=1 ASAN_OPTIONS=detect_leaks=0 python3 -B "$repo/tests/run002-tl18-desktop/check-first-refusal.py" >"$out/first-refusal-host.log"
grep -Fxq 'HOST START PASS 28 cases, trace/nontrace' "$out/first-refusal-host.log"
grep -Fxq 'HOST PLATFORM PASS 16 cases, trace/nontrace' "$out/first-refusal-host.log"
python3 -B "$repo/tests/run002-tl18-desktop/check-ram-suite.py" >"$out/ram-suite-host.log"
grep -Fxq 'HOST_RAM_SUITE=PASS archives=85 early_exit_cleanup=1 boot=sh launch=bash ZIP=production GPU=NOT_RUN' "$out/ram-suite-host.log"
grep -Fxq 'HOST_RAM_LAUNCHER=PASS partial_retry=2 collisions_refused=3 missing_cmp_refused=1 boot_activation=0' "$out/ram-suite-host.log"
python3 -B "$run/app_server/stage-ram-suite.py" "$out/ram-suite" >"$out/ram-suite.sha256"
(cd "$out/ram-suite" && sha256sum --quiet -c "$out/ram-suite.sha256")
python3 -B "$run/boot/media/stage-ram-data.py" "$out/ram-data" "$out/ram-suite" \
    "$(git -C "$repo" rev-parse HEAD)" >"$out/ram-data-stage.log"
(cd "$out/ram-data" && sha256sum --quiet -c <(tail -n +3 BUILD.txt) && sha256sum * >"$out/ram-data.sha256")
cmp "$out/ram-suite/N150-Run.sh" "$out/ram-data/N150-Run.sh"
python3 -B "$repo/tests/run002-tl18-desktop/check-ram-return.py" >"$out/ram-return-host.log"
grep -Fxq 'HOST_RAM_RETURN=PASS consistent=6 rejected=79 mutations=79 bad_build=4 fixtures=synthetic hardware=NOT_RUN' "$out/ram-return-host.log"
grep -Fxq 'RAM_MANIFEST_PINS=PASS correct=2 crossed_refused=2' "$out/ram-return-host.log"
bash "$run/boot/stage-bcs0.sh" "$os"
python3 -B "$run/boot/stage-live-desktop.py" "$os" "$out/desktop.sha256"
python3 -B "$run/app_server/stage-desktop-session.py" "$os" "$out/desktop.sha256"
TL18_PROFILE=1 python3 -B "$run/app_server/stage-desktop-run.py" "$os" "$out/desktop.sha256"
# Qualify the same service profile as a [desktop session] Live.
# This includes the pinned VA declarations and Mesa entropy tables.
# It does not publish any runtime permission or enable AVP.
export N150_NATIVE_MESA=1
python3 -B "$run/boot/stage-live-service.py" "$os" "$out/service.sha256" --desktop
service=src/add-ons/kernel/generic/n150_offscreen_review
grep -Fxq '#define N150_DESKTOP_TILE_FILE 1' "$os/$service/NativeRenderService.cpp"
for input in NativeTileDefaults.cpp media/NativeVp9Probe.h media/TileWire.h; do
    grep -Fqx "$(cd "$os" && sha256sum "$service/$input")" "$out/service.sha256"
done
printf 'DESKTOP_TILE_INPUTS=PASS GPU=NOT_RUN\n'
python3 -B "$run/boot/stage-rcs-grant.py" "$os"
python3 -B "$run/media/stage-vcs-grant.py" "$os"
# Compile the private ABI and both owners as one relocatable object.
# This sibling exists only in this throwaway SDK checkout, never in Live.
python3 -B "$here/stage-private-controls.py" "$os" "$out/controls.sha256"
# Kernel console is compiled as a dependency of the desktop driver targets.
# Retain its exact staged input separately, not as evidence of a live caller.
console=src/system/kernel/debug/frame_buffer_console.cpp
(cd "$os" && sha256sum "$console" >"$out/console-source.sha256")
(cd "$os" && sha256sum --quiet -c "$out/desktop.sha256" "$out/service.sha256" "$out/controls.sha256" "$out/console-source.sha256")
git -C "$os" diff --check
docker run --rm -i -v "$os:/src" -w /src -e HOME=/tmp -e TERM=dumb -e N150_OWNER="$(id -u):$(id -g)" \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
    "$image" bash -euo pipefail -s <<'BUILD' 2>&1 | tee "$out/container.log"
mkdir generated.x86_64
# Jam runs inside the pinned container. Restore only generated directory
# ownership so the unprivileged runner can unlink the disposable build.
# Do not follow symlinks or change hard-linked Git objects or source files.
trap 'find /src/generated.x86_64 -xdev -type d -exec chown -h "$N150_OWNER" {} +' EXIT
cd generated.x86_64
../configure --cross-tools-prefix /tools/cross-tools-x86_64/bin/x86_64-unknown-haiku- --distro-compatibility default
targets=(intel_extreme_n150_candidate n150_display_owner n150_platform_46d4_contract
    n150_offscreen_review '<driver>n150_render' app_server n150_desktop_run n150_private_controls.o)
jam -n "${targets[@]}" >desktop-units.log 2>&1 || { tail -100 desktop-units.log; exit 1; }
for unit in N150DesktopRun N150FrameClient NativeFrameArena FrameRing NativeVcsEngine NativeTileDefaults RcsContext RcsStage NativeRcsGgtt PinnedRcsMemory NativeRcsWindow NativeRenderDriver NativeRenderService N150PrivateService N150PrivateFile N150PrivateOwners; do
    grep -Fq "$unit.cpp" desktop-units.log || { echo "missing unit $unit"; exit 1; }
done
jam -j4 "${targets[@]}"
BUILD
(cd "$os" && sha256sum --quiet -c "$out/desktop.sha256" "$out/service.sha256" "$out/controls.sha256" "$out/console-source.sha256")
mapfile -t controls < <(find "$os/generated.x86_64" -type f -name n150_private_controls.o)
test "${#controls[@]}" = 1
cp "${controls[0]}" "$out/n150_private_controls.o"
bash "$here/check-private-controls.sh" "$out/n150_private_controls.o"
(cd "$out" && sha256sum n150_private_controls.o >private-object.sha256)
root=$os/generated.x86_64/objects/haiku/x86_64/release
# These exact files were also produced by the prior native desktop builds.
# Record their identity without triggering a second build or packaging an ISO.
console_object=system/kernel/debug/frame_buffer_console.o
kernel_image=system/kernel/kernel_x86_64
for name in "$console_object" "$kernel_image"; do
    test -s "$root/$name"
    readelf -h "$root/$name" >"$out/$(basename "$name").elf"
    grep -q 'Class:.*ELF64' "$out/$(basename "$name").elf"
    grep -q 'Advanced Micro Devices X86-64' "$out/$(basename "$name").elf"
    cp "$root/$name" "$out/$(basename "$name")"
    cmp "$root/$name" "$out/$(basename "$name")"
done
(cd "$out" && sha256sum frame_buffer_console.o kernel_x86_64 >console-elf.sha256)
(cd "$out" && sha256sum --quiet -c console-elf.sha256)
printf 'NATIVE_CONSOLE_OBJECT=PASS KERNEL_LINK=PASS ACTIVE_PUBLISHER=NOT_TESTED HW=NOT_RUN\n' | tee "$out/console-status.txt"
for name in intel_extreme_n150_candidate n150_display_owner n150_platform_46d4_contract n150_offscreen_review n150_render app_server n150_desktop_run; do
    mapfile -t files < <(find "$root" -name "$name" -type f)
    test "${#files[@]}" -eq 1
    readelf -h -d "${files[0]}" >"$out/$name.elf"
    grep -q 'Advanced Micro Devices X86-64' "$out/$name.elf"
    if grep -Eq 'NEEDED.*\[(libc\.so|libpthread\.so|ld-linux)' "$out/$name.elf"; then exit 1; fi
    cp "${files[0]}" "$out/$name"
    (cd "$out" && sha256sum "$name") >>"$out/desktop-elf.sha256"
done
for name in app_server n150_desktop_run; do
    grep -aFq '/boot/system/bin/n150_desktop_run' "$out/$name"
    grep -aFq 'n150.tl18.vcs' "$out/$name"
    grep -aFq 'n150.tl18.rcs' "$out/$name"
done
nm -uC "$out/n150_desktop_run" >"$out/desktop-run.imports"
if grep -Eq ' (open|ioctl|_kern_open|_kern_ioctl)(@|$)' "$out/desktop-run.imports"; then exit 1; fi
for symbol in 'BView::CopyBits(' 'BView::FillRegion(' 'BScreen::ReadBitmap(' '_get_next_image_info'; do
    grep -Fq "$symbol" "$out/desktop-run.imports"
done
for name in n150_offscreen_review n150_render intel_extreme_n150_candidate; do
    grep -aFq 'generic/n150_offscreen_review/render_service/v7' "$out/$name"
    if grep -aEq 'generic/n150_offscreen_review/render_service/v[0-68-9]' "$out/$name"; then exit 1; fi
done
for marker in 'N150_RCS_DRAW rc=' 'N150_VCS_IDR rc=' 'renku/n150/rcs-grant/v1' 'renku/n150/vcs-grant/v1'; do
    grep -aFq "$marker" "$out/n150_offscreen_review"
done
for name in n150_offscreen_review n150_platform_46d4_contract; do
    grep -aFq 'generic/n150_platform_46d4_contract/peer/v3' "$out/$name"
done
grep -aFq 'N150 Iris private VM' "$out/n150_offscreen_review"
python3 -B "$run/boot/check-desktop-ledger.py" "$out/n150_offscreen_review" "$out/n150_platform_46d4_contract"
grep -aFq 'generic/n150_offscreen_review/media_port/v1' "$out/n150_render"
printf 'IRIS_VM_CODE=present IRIS_PROVIDER=NOT_TESTED IRIS_HW=NOT_RUN\n'
grep -aFq 'N150 CPU frame verification' "$out/n150_offscreen_review"
grep -aFq 'renku/n150/scanout-gate/v4' "$out/n150_display_owner"
TL18_PROFILE=1 python3 -B "$run/app_server/verify-desktop-session.py" "$out/app_server" | tee "$out/client.txt"
python3 -B "$run/app_server/verify-desktop-run.py" "$out/n150_desktop_run" "$out/app_server" \
    --native-dir "$out" | tee "$out/desktop-pair.txt"
(cd "$out" && sha256sum --quiet -c desktop-elf.sha256)
# The original late build above stays independently verified. Compile the
# delayed-window variant from the same pinned checkout without installing it.
grep -aFq 'renku/n150/cpu-display/v2' "$out/frame_buffer_console.o"
grep -aFq 'renku/n150/cpu-display/v2' "$out/kernel_x86_64"
cp -R "$os/src/servers/app" "$work/app-late"
cp "$out/desktop.sha256" "$out/desktop-bound.sha256"
python3 -B "$run/app_server/stage-bound-compositor.py" "$os" "$out/desktop-bound.sha256" --stage-bound-windows
git -C "$os" diff --check
docker run --rm -i -v "$os:/src" -w /src/generated.x86_64 -e HOME=/tmp -e TERM=dumb -e N150_OWNER="$(id -u):$(id -g)" \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
    "$image" bash -euo pipefail -s <<'BOUND' 2>&1 | tee "$out/container-bound.log"
trap 'find /src/generated.x86_64 -xdev -type d -exec chown -h "$N150_OWNER" {} +' EXIT
jam -j4 app_server
BOUND
(cd "$os" && sha256sum --quiet -c "$out/desktop-bound.sha256" "$out/console-source.sha256")
mapfile -t bound < <(find "$root" -name app_server -type f)
test "${#bound[@]}" = 1
cp "${bound[0]}" "$out/app_server.bound"
readelf -h -d "$out/app_server.bound" >"$out/app_server.bound.elf"
grep -q 'Advanced Micro Devices X86-64' "$out/app_server.bound.elf"
if grep -Eq 'NEEDED.*\[(libc\.so|libpthread\.so|ld-linux)' "$out/app_server.bound.elf"; then exit 1; fi
grep -aFq 'app_server TL18 compose_prepared windows=' "$out/app_server.bound"
if grep -aFq 'app_server TL18 compose_start verified=' "$out/app_server.bound"; then exit 1; fi
(cd "$out" && sha256sum app_server.bound >bound-elf.sha256 && sha256sum --quiet -c desktop-elf.sha256)
printf 'NATIVE_BOUND_WINDOWS=PASS ACTIVE_PUBLISHER=NOT_TESTED HW=NOT_RUN\n'
# A third build pairs the RAM-only panel and its app_server client. Restore
# the exact late inputs in this disposable checkout before staging the pair.
cp -R "$work/app-late/." "$os/src/servers/app/"
(cd "$os" && sha256sum --quiet -c "$out/desktop.sha256" "$out/service.sha256")
cp "$out/desktop.sha256" "$out/desktop-ram.sha256"
python3 -B "$run/app_server/stage-bound-compositor.py" "$os" "$out/desktop-ram.sha256" \
    --stage-bound-windows --ram-panel
python3 -B "$run/owner/stage-ram-publisher.py" "$os" "$out/panel-ram.sha256" --stage-ram-publisher
panel=src/add-ons/kernel/drivers/graphics/intel_extreme_n150_candidate
cmp "$os/$panel/RamPanelAbi.h" "$os/src/servers/app/drawing/RamPanelAbi.h"
git -C "$os" diff --check
docker run --rm -i -v "$os:/src" -w /src/generated.x86_64 -e HOME=/tmp -e TERM=dumb -e N150_OWNER="$(id -u):$(id -g)" \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
    "$image" bash -euo pipefail -s <<'RAM' 2>&1 | tee "$out/container-ram.log"
trap 'find /src/generated.x86_64 -xdev -type d -exec chown -h "$N150_OWNER" {} +' EXIT
jam -j4 app_server intel_extreme_n150_candidate
RAM
(cd "$os" && sha256sum --quiet -c "$out/desktop-ram.sha256" "$out/panel-ram.sha256" "$out/console-source.sha256")
for name in app_server intel_extreme_n150_candidate; do
    mapfile -t pair < <(find "$root" -name "$name" -type f)
    test "${#pair[@]}" = 1
    cp "${pair[0]}" "$out/$name.ram"
    readelf -h -d "$out/$name.ram" >"$out/$name.ram.elf"
    grep -q 'Advanced Micro Devices X86-64' "$out/$name.ram.elf"
    if grep -Eq 'NEEDED.*\[(libc\.so|libpthread\.so|ld-linux)' "$out/$name.ram.elf"; then exit 1; fi
    if cmp -s "$out/$name" "$out/$name.ram"; then exit 1; fi
done
nm -C "$out/app_server.ram" >"$work/ram-symbols"
for method in _PublishRamPanel _StopRamPanel; do
    grep -Fq "AccelerantHWInterface::$method(" "$work/ram-symbols"
done
for marker in 'N150_RAM_FRAME ' 'N150 app_server RAM' 'generic/n150_display_owner/v9' 'ram_clone' 'ram_start' 'ram_bind' 'ram_stop' 'ram_resume'; do
    grep -aFq "$marker" "$out/intel_extreme_n150_candidate.ram"
done
if grep -aFq 'N150 scanout' "$out/intel_extreme_n150_candidate.ram"; then exit 1; fi
grep -aFq 'renku/n150/cpu-display/v2' "$out/n150_display_owner"
(cd "$out" && sha256sum app_server.ram intel_extreme_n150_candidate.ram >ram-elf.sha256 \
    && sha256sum --quiet -c ram-elf.sha256 -c bound-elf.sha256 -c desktop-elf.sha256 -c console-elf.sha256)
printf 'NATIVE_RAM_PAIR=PASS CLIENT=LINKED DEVICE=LINKED INSTALLED=0 HW=NOT_RUN\n'
# Compile the authenticated application request separately. Keep the RAM
# pair without an activation endpoint as an independent comparison.
cp "$out/desktop-ram.sha256" "$out/desktop-control.sha256"
python3 -B "$run/app_server/stage-ram-control.py" "$os" "$out/desktop-control.sha256" --stage-ram-control
python3 -B "$here/stage-ram-report.py" "$os" >"$out/ram-report-source.sha256"
git -C "$os" diff --check
docker run --rm -i -v "$os:/src" -w /src/generated.x86_64 -e HOME=/tmp -e TERM=dumb -e N150_OWNER="$(id -u):$(id -g)" \
    -e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
    "$image" bash -euo pipefail -s <<'CONTROL' 2>&1 | tee "$out/container-control.log"
trap 'find /src/generated.x86_64 -xdev -type d -exec chown -h "$N150_OWNER" {} +' EXIT
jam -j4 app_server n150_desktop_run n150_suite_report
CONTROL
(cd "$os" && sha256sum --quiet -c "$out/desktop-control.sha256" "$out/ram-report-source.sha256" "$out/panel-ram.sha256" "$out/console-source.sha256")
mapfile -t writers < <(find "$root" -name n150_suite_report -type f)
test "${#writers[@]}" = 1
cp "${writers[0]}" "$out/n150_suite_report.control"
readelf -h -d "$out/n150_suite_report.control" >"$out/n150_suite_report.control.elf"
grep -q 'Advanced Micro Devices X86-64' "$out/n150_suite_report.control.elf"
if grep -Eq 'NEEDED.*\[(libc\.so|libpthread\.so|ld-linux)' "$out/n150_suite_report.control.elf"; then exit 1; fi
for marker in activate.log restore.log returnview.log keepactive.log keepback.log /boot/home/Desktop/N150-Results.zip; do
    grep -aFq "$marker" "$out/n150_suite_report.control"
done
for name in app_server n150_desktop_run; do
    mapfile -t pair < <(find "$root" -name "$name" -type f)
    test "${#pair[@]}" = 1
    cp "${pair[0]}" "$out/$name.control"
    readelf -h -d "$out/$name.control" >"$out/$name.control.elf"
    grep -q 'Advanced Micro Devices X86-64' "$out/$name.control.elf"
    if grep -Eq 'NEEDED.*\[(libc\.so|libpthread\.so|ld-linux)' "$out/$name.control.elf"; then exit 1; fi
    for marker in n150.tl18.panel application/x-vnd.RenkuOS-N150Panel /boot/system/bin/n150_desktop_run; do
        grep -aFq "$marker" "$out/$name.control"
    done
done
for arg in --start-desktop --stop-desktop --retained-active --retained-returned; do grep -aFq -- "$arg" "$out/n150_desktop_run.control"; done
nm -uC "$out/n150_desktop_run.control" >"$out/desktop-control.imports"
if grep -Eq ' (open|ioctl|_kern_open|_kern_ioctl)(@|$)' "$out/desktop-control.imports"; then exit 1; fi
(cd "$out" && sha256sum app_server.control n150_desktop_run.control n150_suite_report.control > control-elf.sha256 \
    && sha256sum --quiet -c control-elf.sha256 -c ram-elf.sha256 -c desktop-elf.sha256 -c bound-elf.sha256)
TL18_PROFILE=1 python3 -B "$run/app_server/verify-desktop-session.py" "$out/app_server.control" --ram-profile \
    | tee "$out/ram-control-elf-route.log"
python3 -B "$run/app_server/verify-desktop-run.py" "$out/n150_desktop_run.control" "$out/app_server.control" \
    | tee "$out/ram-control-command-elf.log"
printf 'NATIVE_PANEL_CONTROL=PASS TOOL=LINKED SERVER=LINKED INSTALLED=0 HW=NOT_RUN\n'
printf 'NATIVE_DESKTOP_COMPONENTS=PASS GPU=NOT_RUN\n'
