#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Exercise the real render service, transaction, driver and user API on a model.
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
h=tests/run002-vtd-native
m=tests/run002-m2
t=tests/run002-tl18
cxx=("${CXX:-g++}" -DN150_DESKTOP_SESSION -I"$t" -std=c++17 -O1 -Wall -Wextra -Werror -pthread -fsanitize="${SANITIZE:-undefined}"
    -fno-sanitize-recover=all -I"$work/headers/private/kernel" -I"$h" -Itests/run002-mock
    -I"$base" -I"$base/boot" -I"$base/kernel" -I"$base/owner" -I"$base/acpi" -I"$base/pci"
    -I"$base/render" -I"$base/app_server" -I"$m" -Itests/run002-buffer-lab -Itests/run002-tiled
    '-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"')
if [[ ${N150_TEST_ENGINES:-0} == 1 ]]; then
    cxx+=(-DN150_DESKTOP_RCS -DN150_DESKTOP_VCS -DN150_TEST_VD0_OBSERVATIONS -I"$base/media")
    if [[ ${N150_TEST_MEDIA:-0} == 1 ]]; then
        [[ ${N150_TEST_IRIS:-0} != 1 ]] || { echo "Use a separate Iris test authority" >&2; exit 2; }
        cxx+=(-DN150_DESKTOP_MEDIA_FILE -DN150_TEST_MEDIA_OWNER)
        if [[ ${N150_TEST_LIVE_PORTS:-0} == 1 ]]; then
            cxx+=(-DN150_DESKTOP_LIVE_PORTS -DN150_DESKTOP_IRIS_PORT -DN150_DESKTOP_IRIS)
        fi
    fi
    if [[ ${N150_TEST_LIVE_PORTS:-0} == 1 && ${N150_TEST_MEDIA:-0} != 1 ]]; then
        [[ ${N150_TEST_IRIS:-0} != 1 ]] || exit 2
        cxx+=(-DN150_DESKTOP_MEDIA_FILE -DN150_DESKTOP_LIVE_PORTS -DN150_DESKTOP_IRIS_PORT
            -DN150_DESKTOP_IRIS -DN150_TEST_NO_POLICY)
    fi
    case ${N150_TEST_IRIS:-0} in
        0) ;;
        1) cxx+=(-DN150_DESKTOP_IRIS -DN150_TEST_IRIS_OWNER -DN150_DESKTOP_IRIS_PORT) ;;
        empty) cxx+=(-DN150_DESKTOP_IRIS) ;;
        *) exit 2 ;;
    esac
elif [[ ${N150_TEST_IRIS:-0} == 1 || ${N150_TEST_MEDIA:-0} == 1 ]]; then
    echo "N150_TEST_IRIS and N150_TEST_MEDIA require N150_TEST_ENGINES=1" >&2
    exit 2
fi
tile_sources=()
if [[ -n ${N150_MESA_TABLES:-} && -n ${N150_TILE_VA:-} ]]; then
    cxx+=(-DN150_DESKTOP_TILE_FILE -isystem "$N150_TILE_VA" -isystem "$N150_MESA_TABLES")
    tile_sources+=("$base/media/NativeTileDefaults.cpp")
fi
if [[ -n ${N150_OS_PARTS:-} ]]; then
    cxx+=(-DN150_TEST_USER_COPY)
fi
"${cxx[@]}" "$t/live-qualification.cpp" -o "$work/live-qualification"
"$work/live-qualification"
"${cxx[@]}" "$t/frame-cache.cpp" "$base/kernel/NativeCache.cpp" -o "$work/frame-cache"
"$work/frame-cache"
"${cxx[@]}" "$t/staging.cpp" -o "$work/staging"
"$work/staging"
sed -n '/^status_t transferRegions(/,/^}/p' "$base/kernel/NativeRenderService.cpp" > "$work/regions.inc"
"${cxx[@]}" -I"$work" "$t/verification.cpp" -o "$work/verification"
"$work/verification"
python3 -B "$t/fixture.py" "$work"
if [[ ${N150_TEST_RAM_OWNER:-0} == 1 || ${N150_TEST_RAM_DRIVER:-0} == 1 ]]; then
    python3 -B tests/run002-gop/prepare.py "$work/staged"
    python3 -B tests/run002-panel/ram-service.py "$work" "${N150_TEST_RAM_DRIVER:-0}"
fi
(
repo=$(cd "$(dirname "$0")/../.." && pwd)
run=$repo/experiments/run002
t=$repo/tests/run002-panel
cd "$work"
bash "$repo/tests/run002-probe-stack/prepare-probe-mock.sh" "$repo"
cp -R "$repo/src/add-ons/kernel/drivers/graphics/intel_extreme" candidate
cp "$run"/owner/{ScanoutGate.h,NativeDisplayOwner.h,DisplayPublisher.inc,CandidateBootExercise.h,CandidateBootResult.h,CandidateSubmission.h} candidate/
python3 -B "$t/prepare.py" "$run/owner/stage-display-candidate.sh"
if [[ ${N150_TEST_RAM_DRIVER:-0} == 1 ]]; then
    python3 -B "$t/ram-publisher-fixture.py" "$run/owner/stage-ram-publisher.py" --service
fi
cxx=( "${CXX:-g++}" -std=c++17 -pthread -O1 -g -Wall -Wextra -Werror
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -fstack-usage
    -Imock -I"$repo/headers/private/graphics/intel_extreme" -I"$run" -I"$run/pci"
    -I"$run/boot" -I"$run/owner" -I"$run/kernel" -Icandidate -I"$t" )
cxx+=(-fPIC -fvisibility=hidden -DTL_PANEL_BRIDGE -DN150_DESKTOP_SESSION -I"$run/render")
if [[ ${N150_TEST_MEDIA:-0} == 1 && ${N150_TEST_LIVE_PORTS:-0} != 1 ]]; then
    cxx+=(-DN150_DESKTOP_VCS -DN150_DESKTOP_MEDIA_FILE)
fi
"${cxx[@]}" -c "$run/owner/NativeDisplayOwner.cpp" -o owner.o
"${cxx[@]}" -c "$run/owner/NativeScanout.cpp" -o scan.o
"${cxx[@]}" -c panel.cpp -o panel.o
"${cxx[@]}" -shared -Wl,-Bsymbolic panel.o owner.o scan.o -o panel.so
)
( cd "$work" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - ) < "$base/boot/renku-efi-inventory.patch"
"${cxx[@]}" -DdispatchBcs=realDispatchBcs -c "$base/BcsDispatch.cpp" -o "$work/dispatch.o"
"${cxx[@]}" -Dcreate_area=create_surface_area -Ddelete_area=delete_surface_area \
    -include "$m/driver.h" -c "$base/kernel/NativeRenderDriver.cpp" -o "$work/driver.o"
extra=()
job="$base/CopyJob.cpp"
if [[ -n ${N150_OS_PARTS:-} ]]; then
    scene=tests/run002-tl18-desktop
    if [[ -f "$N150_OS_PARTS/src/kits/interface/Region.cpp" ]]; then
        bash "$scene/check-regions.sh" "$N150_OS_PARTS"
    fi
    python3 -B "$scene/stage.py" "$N150_OS_PARTS" "$work"
    cxx+=(-DN150_TEST_DRAWING -I"$work" -I"$scene" -include SessionScene.h)
    "${cxx[@]}" -Dsystem_time=desktop_time -c "$scene/SessionScene.cpp" -o "$work/scene.o"
    "${cxx[@]}" -fno-builtin-memcpy -c "$job" -o "$work/job.o"
    job="$work/job.o"
    cxx+=(-fno-builtin-memset)
    extra=(-Wl,--wrap=memcpy,--wrap=memset "$work/scene.o" "$base/app_server/"{N150FrameClient,N150TiledRenderer,N150ScreenDamage}.cpp)
fi
sources=(
    "$base/kernel/"{NativeFrameArena,NativeTranslatedDma,NativeVtdImage,NativeIdentityBackend,NativeEnginePark,Platform46d4}.cpp
    "$base/kernel/"{CandidateBootExercise,CandidateEngineOwner,NativeVtdOwner,NativeCopySession,NativeCopyController,NativeCopyStage,NativeGpuMmio,NativeForcewake,NativeEngineTopology,NativeCachePolicy,CandidateVendorProfile}.cpp
    "$base/"{FrameRing,VtdRegisterLease,VtdPredecessor,PinnedCopyMemory,BcsContext,GgttReservation,BcsPollingBinding}.cpp
)
if [[ ${N150_TEST_ENGINES:-0} == 1 ]]; then
    sources+=("$base/kernel/"{NativeVcsEngine,NativeRcsWindow,NativeRcsGgtt}.cpp
        "$base/"{PinnedRcsMemory,rcs/RcsContext,rcs/RcsStage}.cpp)
fi
if [[ ${N150_TEST_MEDIA:-0} == 1 && -n ${N150_TEST_MEDIA_DSO:-} ]]; then
    cxx+=(-DN150_TEST_MEDIA_FFMPEG)
    extra+=("$N150_TEST_MEDIA_DSO/libmediafixture.so" -Wl,-rpath,"$N150_TEST_MEDIA_DSO")
fi
"${cxx[@]}" "$work/model.cpp" "$work/client.cpp" "$t/peer.cpp" "${sources[@]}" "${tile_sources[@]}" \
    "$job" "${extra[@]}" "$work"/{driver,dispatch}.o "$work/panel.so" -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/test"
if [[ ${N150_TEST_MEDIA:-0} == 1 ]]; then
    N150_TEST_MEDIA_ISSUER=1 "$work/test" "$@"
fi
if [[ ${SANITIZE:-} == *address* ]]; then
    "$work/test" "$@"
else
    stdbuf -oL "$work/test" "$@"
fi
