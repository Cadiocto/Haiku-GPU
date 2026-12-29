#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
trap 'printf "IRIS_CAPTURE_FAILURE_LINE=%s\n" "$LINENO" >&2' ERR
ulimit -c 0
here=$(cd "$(dirname "$0")" && pwd -P)
out=$(realpath -e "$2")
cd "$1"
test ! -e /dev/dri && test ! -L /dev/dri || exit 77
test ! -e batch0 && test ! -e batch1 && test ! -e reference
test ! -e seed0 && test ! -L seed0
test ! -e repeat && test ! -L repeat
umask 077
mkdir state
trap 'rm -f client-source client-source.cpp client-control triangle[0-9]* reference batch0 batch1 state/[0-9]* seed0/[0-9]*; rmdir state; if [[ -d repeat ]]; then rm -f repeat/[0-9]*; rmdir repeat; fi; if [[ -d seed0 ]]; then rmdir seed0; fi' EXIT
base=(env -i PATH=/usr/bin:/bin MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false)
lib="$PWD/host-mesa/lib"
shim="$PWD/build/src/intel/tools/libintel_noop_drm_shim.so"
LD_LIBRARY_PATH="$lib" ldd ./probe >"$out/links.txt"
for soname in libEGL.so.1 libGLESv2.so.2 libgallium-25.3.6.so libdrm.so.2; do
    grep -F "$soname => $lib/$soname " "$out/links.txt"
done
# Require the actual GL runtime profile, not a dispatch library name.
run_sample() {
    local prefix=$1
    shift
    test ! -e batch0 && test ! -e batch1
    timeout 35 "${base[@]}" "$@" VERIFY_SW=1 LIBGL_ALWAYS_SOFTWARE=true GALLIUM_DRIVER=llvmpipe \
        ./probe 2>"$out/${prefix}cpu.txt"
    grep -F '3071 other words unchanged. CPU PASS' "$out/${prefix}cpu.txt"
    # Mesa's own drm-shim tool is scoped to this disposable sample. The sample
    # exits after glFlush without waiting on the null driver or importing data.
    timeout 35 "${base[@]}" "$@" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
        INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
        ./probe 2>"$out/${prefix}iris.txt"
    grep -E '^XGL .*ADL-N.*Mesa 25\.3\.6.*\| iris$' "$out/${prefix}iris.txt"
    grep -Fx 'XSTOP metadata-only' "$out/${prefix}iris.txt"
    python3 -B "$here/check.py" "$out/${prefix}iris.txt"
    python3 -B "$here/layout.py" mesa/src/intel/genxml . "$out/${prefix}iris.txt" | tee "$out/${prefix}layout.txt"
    if [[ $prefix == compute- || $prefix == repeat- ]]; then
        local tests="$here/../../../../tests/run002-iris"
        cmp "$tests/cold-layout.txt" "$out/${prefix}layout.txt"
        # Confirm both sets of immutable inputs against the independent
        # run 12 pins. Neither snapshots nor instructions leave the sandbox.
        awk '/^STATE_HASH / {print $5 "  state/" $2}' "$tests/cold-layout.txt" |
            sha256sum --quiet -c -
        if [[ $prefix == compute- ]]; then
            cp state/5 reference
            chmod 400 reference
            mv state seed0
            mkdir state
        else
            cmp reference state/5
            cmp seed0/02 seed0/7
            cmp state/02 state/7
            N150_IRIS_FULL_INPUTS=1 N150_IRIS_CPU_DIR="$PWD" bash "$tests/check-file.sh" | tee "$out/context.txt"
            grep -Fx 'PASS CPU Iris 26 full object inputs through file ioctls, seeds 0 and 65536, GPU=NOT_RUN' "$out/context.txt"
            grep -Fx 'PASS CPU Iris independent program, both batches, 5 full immutable objects, GPU=NOT_RUN' "$out/context.txt"
        fi
    fi
    rm -f batch0 batch1 state/[0-9]*
}
python3 -B "$here/test-resources.py"
run_sample ''
run_sample core- N150_CORE=1
grep -F 'Core Profile' "$out/core-iris.txt"
grep -F 'OpenGL ES' "$out/iris.txt"
if cmp -s "$out/layout.txt" "$out/core-layout.txt"; then
    echo ES_AND_CORE_LAYOUT=IDENTICAL
else
    echo ES_AND_CORE_LAYOUT=DIFFERENT
    diff -u "$out/layout.txt" "$out/core-layout.txt" || test $? = 1
fi

# A compute context has no window to draw into. Isolate the default
# framebuffer allocation from the choice of API and SSBO contents.
run_sample compute- N150_CAPTURE_INPUTS=1 N150_CORE=1 N150_COMPUTE_ONLY=1
run_sample repeat- N150_CAPTURE_INPUTS=1 N150_CORE=1 N150_COMPUTE_ONLY=1 N150_SECOND_CONTEXT=1
for prefix in compute- repeat-; do
    grep -F 'Core Profile' "$out/${prefix}iris.txt"
    grep -E '^AUX_OBJECT 0x[0-9a-f]+ 2097152 nonzero_bytes 0$' "$out/${prefix}layout.txt"
    grep -E '^PROGRAM_OBJECT .* 0 65536 [a-f0-9]{64}$' "$out/${prefix}layout.txt"
done
grep -Fx 'XCASE desktop=1 pbuffer=0 seed=0' "$out/compute-iris.txt"
grep -Fx 'XCASE desktop=1 pbuffer=0 seed=65536' "$out/repeat-iris.txt"
cmp "$out/compute-layout.txt" "$out/repeat-layout.txt"
cmp <(grep '^PROGRAM_OBJECT ' "$out/core-layout.txt") <(grep '^PROGRAM_OBJECT ' "$out/compute-layout.txt")
echo 'CORE_COMPUTE_REPEAT=PASS GPU=NOT_RUN'

source "$here/client-capture.sh"
