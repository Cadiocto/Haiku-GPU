#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux EGL test and optional syntax/ABI check with the actual port headers.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002/rcs
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
cxx=("${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined
    -fno-sanitize-recover=all -I"$d")
if [[ -n ${KHRONOS_HEADERS:-} ]]; then cxx+=(-isystem "$KHRONOS_HEADERS"); fi
if [[ $# -ne 0 && $# -ne 2 ]]; then echo "check.sh [LIBDRM_INCLUDE_DIR MESA_ROOT]" >&2; exit 2; fi
if [[ $# -eq 2 ]]; then
    while read -r hash path; do
        test "$(git hash-object "$1/$path")" = "$hash"
    done < "$t/libdrm.git"
    rel=src/egl/drivers/haiku
    mkdir -p "$w/mesa/$rel" "$w/mesa/src/egl/main"
    cp "$2/$rel/egl_haiku.cpp" "$w/mesa/$rel/"
    cp "$2/src/egl/main/eglapi.c" "$w/mesa/src/egl/main/"
    pci=src/intel/dev/intel_device_info.c
    manager=src/gallium/drivers/iris/iris_bufmgr.c
    if [[ -f "$2/$pci" || -f "$2/$manager" ]]; then
        for file in "$pci" "$manager"; do
            mkdir -p "$w/mesa/$(dirname "$file")"
            cp "$2/$file" "$w/mesa/$file"
        done
        kmd=src/gallium/drivers/iris/i915/iris_kmd_backend.c
        backend="$2/$kmd"
        # The NEXT kit stores this pinned file in its CROSS reference.
        if [[ ! -f "$backend" && -f "$2/../../../TL18-CROSS/roles/mesa/$kmd" ]]; then
            backend="$2/../../../TL18-CROSS/roles/mesa/$kmd"
        fi
        mkdir -p "$w/mesa/$(dirname "$kmd")"
        cp "$backend" "$w/mesa/$kmd"
        python3 -B "$d/stage-iris.py" "$w/mesa"
        state="$2/src/gallium/drivers/iris/iris_state.c"
        if [[ -f "$state" ]]; then python3 -B "$t/check-aux.py" "$state"; fi
        sed -n '/^   struct drm_i915_gem_exec_object2 \*validation_list =/,/^   free(index_for_handle);/p' \
            "$w/mesa/$kmd" >"$w/validation.inc"
        sed -n '/^   struct drm_i915_gem_execbuffer2 execbuf =/,/N150 trace end/p' \
            "$w/mesa/$kmd" >"$w/submit.inc"
        uapi="$2/include/drm-uapi"
        if [[ -d "$uapi" ]]; then
            test "$(git hash-object "$uapi/i915_drm.h")" = 8d72d6f941c1455918464c827887fb38d294d564
            test "$(git hash-object "$uapi/drm.h")" = dd4addf2bf4422992f4f54fbe6ffdca4875c99a2
            test "$(git hash-object "$uapi/drm_mode.h")" = 7040e7ea80c79d61c4ce02534b0150eb4e4c8a8b
        else
            # The NEXT kit has just the libdrm copy of the i915 UAPI.
            uapi=$1
        fi
        for mode in 0 1; do
            target=(-U__HAIKU__)
            if (( mode )); then target=(-D__HAIKU__ -U__linux__ -DB_USE_POSITIVE_POSIX_ERRORS); fi
            "${CC:-cc}" -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Wformat=2 -Werror \
                -fsanitize=undefined -fno-sanitize-recover=all -I"$w" -isystem "$uapi" \
                "${target[@]}" -DEXPECT_WA=$mode \
                "$t/validation.c" -o "$w/validation"
            N150_IRIS_TRACE=0 "$w/validation" 2>"$w/trace"
            test ! -s "$w/trace" || { cat "$w/trace" >&2; exit 1; }
        done
        N150_IRIS_TRACE=1 "$w/validation" 2>"$w/trace"
        python3 -B "$t/check-trace.py" --fixture "$w/trace"
        FIXTURE_FAIL_COMPUTE=1 N150_IRIS_TRACE=1 "$w/validation" 2>"$w/reject"
        grep -E '^N150_REQ compute 2 0 64 0xc1801 5 2 -[1-9][0-9]*$' "$w/reject"
        if python3 -B "$t/check-trace.py" "$w/reject" 2>"$w/reason"; then exit 1; fi
        grep -q 'compute ctx=2 rejected rc=-' "$w/reason"
        # A failed log write must not overwrite the submission errno.
        FIXTURE_FAIL_COMPUTE=1 N150_IRIS_TRACE=1 "$w/validation" 2>/dev/full
        echo 'PASS mock i915 EIO rejected, original errno retained on full trace sink'
        # Only the disposable test client opts into fail-stop behaviour.
        # Neither path can return to Mesa and signal a synthetic fence.
        FIXTURE_FAIL_COMPUTE=1 FIXTURE_UNSUPPORTED=1 "$w/validation"
        N150_IRIS_STOP_ON_ERROR=1 "$w/validation"
        for code in 1 2; do
            extra=()
            if (( code == 1 )); then extra=(FIXTURE_UNSUPPORTED=1); fi
            rc=0
            env FIXTURE_FAIL_COMPUTE=1 N150_IRIS_STOP_ON_ERROR=1 "${extra[@]}" \
                N150_IRIS_TRACE=1 "$w/validation" 2>"$w/issue" || rc=$?
            test "$rc" = "$code"
            test "$(grep -c '^N150_END$' "$w/issue")" = 2
            grep -Eq '^N150_REQ compute 2 0 64 0xc1801 5 2 -[1-9][0-9]*$' "$w/issue"
        done
        echo 'PASS disposable Iris client stops at unsupported ioctl (1) or EIO (2) before Mesa recovery'
        test "$(git hash-object "$w/mesa/$pci")" = 34f2b1b2b647016d80452a240a08e7061f3d4dba
        test "$(git hash-object "$w/mesa/$manager")" = 589e26fac0df6f2ad89b7abc0df2d438b306b22b
    else
        # The TL18 recovery kit contains only the two EGL source files.
        python3 -B - "$d/stage-iris.py" "$w/mesa" <<'PYTHON'
from pathlib import Path
import runpy
import sys
runpy.run_path(sys.argv[1])['stage'](Path(sys.argv[2]), egl_fixture=True)
PYTHON
        echo 'KIT_EGL_ONLY=1 full Mesa checkout needed for PCI and bufmgr tests'
    fi
    if python3 -B "$d/stage-iris.py" "$w/mesa" 2>/dev/null; then exit 1; fi
    src="$w/mesa/$rel/egl_haiku.cpp"
    test "$(git hash-object "$src")" = a9b9521b4d3d487465f6b62dc50d73fb93848f76
    api="$w/mesa/src/egl/main/eglapi.c"
    test "$(git hash-object "$api")" = 26134400b960ab0f1c63c700ea46028ff43bf624
    cmp "$w/mesa/$rel/IrisNode.h" "$d/IrisNode.h"
    cmp "$w/mesa/$rel/IrisReceipts.h" "$d/IrisReceipts.h"
    sed -n '/^\/\/ RenkuOS private ABI/,$p' "$src" > "$w/export.inc"
    sed -n '/if (strcmp(procname, "eglRenkuIris.*V1")/,/^   }/p' "$api" > "$w/entry.inc"
    flags=(-isystem "$1" -I"$w" -D__HAIKU__ -U__linux__)
    echo 'PASS Mesa 236dab66 Haiku EGL staged, duplicate rejected'
    python3 -B "$t/loader.py" "$w" "${cxx[@]}" "${flags[@]}"
    python3 -B "$t/context-loader.py" "$w"
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -I"$w" -c "$t/entry.c" -o "$w/entry.o"
    "${cxx[@]}" "${flags[@]}" "$t/node.cpp" "$w/entry.o" -Wl,--wrap=ioctl -o "$w/node"
    "$w/node"
    sed -n '/^\/\/ Only the desktop owner/,/^}$/p' "$src" > "$w/open.inc"
    "${cxx[@]}" "${flags[@]}" "$t/fd.cpp" -Wl,--wrap=ioctl -o "$w/fd"
    "$w/fd"
    if [[ -f "$w/mesa/$pci" ]]; then
        sed -n '/RenkuOS pinned Iris PCI query/,/devinfo->no_hw = false;/p' "$w/mesa/$pci" > "$w/pci.inc"
        sed -n '/^iris_bufmgr_get_for_fd(int fd, bool bo_reuse)/,/^}$/p' "$w/mesa/$manager" > "$w/cache"
        { echo 'struct iris_bufmgr *'; cat "$w/cache"; } > "$w/manager.inc"
        for test in pci manager; do
            "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
                -fno-sanitize-recover=all -I"$d" "${flags[@]}" "$t/$test.c" \
                -Wl,--wrap=ioctl -o "$w/$test"
            "$w/$test"
        done
    fi
fi
"${cxx[@]}" "$d/iris-client.cpp" -ldl -o "$w/client"
# Test the production pixel predicates on independent input patterns.
"${cxx[@]}" "$t/frame-oracle.cpp" -ldl -o "$w/frame-oracle"
"$w/frame-oracle"

if readelf -Wd "$w/client" | grep -E 'NEEDED.*\[lib(EGL|GL)'; then exit 1; fi
printf 'void absent(void) {}\n' | "${CC:-cc}" -shared -fPIC -x c - -o "$w/libEGL.so.1"
code=0
LD_LIBRARY_PATH="$w" "$w/client" --software >"$w/failure" || code=$?
grep -Fx 'UNSUPPORTED stage=egl-symbol-eglBindAPI' "$w/failure"
test "$code" = 77
echo 'PASS isolated GL dispatch and incomplete EGL rejected'
printf 'library unavailable' >"$w/libEGL.so.1"
code=0
LD_LIBRARY_PATH="$w" "$w/client" --require-iris >"$w/failure" || code=$?
test "$code" = 77
grep -Fx 'UNSUPPORTED stage=egl-load' "$w/failure"
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
for driver in llvmpipe softpipe; do
    GALLIUM_DRIVER=$driver "$w/client" --depth-software | tee "$w/depth"
    grep -Fxq "PASS adapter=$driver cycles=2 contexts=2 views=32 draws=2 exact_pixels=32768 depth=24 stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN" "$w/depth"
    GALLIUM_DRIVER=$driver "$w/client" --triangle-software | tee "$w/triangle"
    grep -Fxq "PASS adapter=$driver cycles=2 contexts=2 triangles=2 exact_pixels=2048 stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN" "$w/triangle"
    GALLIUM_DRIVER=$driver "$w/client" --blend-software | tee "$w/blend"
    grep -Fxq "PASS adapter=$driver cycles=2 contexts=2 blends=2 exact_pixels=32768 turns=1,3 stale_refused=2 rcs_receipts=NOT_RUN scanout=NOT_RUN" "$w/blend"
    GALLIUM_DRIVER=$driver "$w/client" --software | tee "$w/frames"
    grep -Fxq "PASS adapter=$driver cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN" "$w/frames"
    GALLIUM_DRIVER=$driver "$w/client" --texture-software | tee "$w/texture"
    grep -Fxq "PASS adapter=$driver cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN" "$w/texture"
    grep -Eq '^IRIS_TEXTURE_METRICS frames=32 fps=[0-9]+[.][0-9]+ cpu_pct=[0-9]+[.][0-9]+ p95_us=[0-9]+ p99_us=[0-9]+ over_16667us=[0-9]+ repeated=0$' "$w/texture"
    if grep -q '^IRIS_RCS_' "$w/texture"; then exit 1; fi
done
"$w/client" --compute-software | tee "$w/compute"
diff -u - "$w/compute" <<'EXPECTED'
SSBO_XOR word=1535 value=0x9e377c46 unchanged=3071 guards=2048
SSBO_XOR word=1535 value=0x9e367c46 unchanged=3071 guards=2048
PASS adapter=llvmpipe cycles=2 compute=2 checked_words=6144 rcs_receipts=NOT_RUN scanout=NOT_RUN
EXPECTED
for mode in --require-iris --compute-iris --texture-iris --triangle-iris --blend-iris --depth-iris; do
    code=0
    "$w/client" "$mode" >"$w/failure" || code=$?
    grep -Fx 'UNSUPPORTED stage=software-renderer' "$w/failure"
    test "$code" = 77
done
echo 'PASS llvmpipe refused as Iris for draw, compute and textures, rc=77'
# Draw-target, same-name storage, route, timeout and binding regressions.
SANITIZE="${SANITIZE:-undefined}" bash "$t/check-exchange-target.sh"

# Consumer texture lifetime and unrelated active-unit binding.
SANITIZE="${SANITIZE:-undefined}" bash "$t/check-exchange-reader-lifecycle.sh"
# Default EGL drawable must actually receive the compositor's color output.
SANITIZE="${SANITIZE:-undefined}" bash "$t/check-default-draw-route.sh"
