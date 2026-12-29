#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
trap 'printf "IRIS_CAPTURE_FAILURE_LINE=%s\n" "$LINENO" >&2' ERR
ulimit -c 0
here=$(cd "$(dirname "$0")" && pwd -P)
out=$(realpath -e "$2")
cd "$1"
test ! -e /dev/dri && test ! -L /dev/dri || exit 77
test ! -e batch0 && test ! -e batch1
umask 077
mkdir state
trap 'rm -f batch0 batch1 state/[0-9]*; rmdir state' EXIT
base=(env -i PATH=/usr/bin:/bin MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false)
# The CPU oracle runs on the distro's llvmpipe without the no-op device.
timeout 35 "${base[@]}" VERIFY_SW=1 LIBGL_ALWAYS_SOFTWARE=true GALLIUM_DRIVER=llvmpipe \
    ./probe 2>"$out/cpu.txt"
grep -F '3071 other words unchanged. CPU PASS' "$out/cpu.txt"
lib="$PWD/host-mesa/lib"
shim="$PWD/build/src/intel/tools/libintel_noop_drm_shim.so"
LD_LIBRARY_PATH="$lib" ldd ./probe >"$out/links.txt"
for soname in libEGL.so.1 libGLESv2.so.2 libgallium-25.3.6.so libdrm.so.2; do
    grep -F "$soname => $lib/$soname " "$out/links.txt"
done
# Mesa's own drm-shim tool is scoped to this disposable sample. The sample
# exits after glFlush without waiting on the null driver or importing data.
timeout 35 "${base[@]}" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
    INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
    ./probe 2>"$out/iris.txt"
grep -E '^XGL .*ADL-N.*Mesa 25\.3\.6.*\| iris$' "$out/iris.txt"
grep -Fx 'XSTOP metadata-only' "$out/iris.txt"
python3 -B "$here/check.py" "$out/iris.txt"
python3 -B "$here/layout.py" mesa/src/intel/genxml . "$out/iris.txt" | tee "$out/layout.txt"
