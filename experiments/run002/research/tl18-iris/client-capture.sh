#!/bin/bash
# SPDX-License-Identifier: MIT
# Sourced at the end of capture.sh. Only the pinned control program is exported by capture.sh.
test ! -e /dev/dri && test ! -L /dev/dri || exit 77
src="$here/../../rcs"
# Preserve exact userland state-query inputs and generators for every
# new CPU-only capture. A historical trace is not proof of a later client.
(cd "$src" && sha256sum iris-client.cpp IrisClientApi.h RcsGlExchange.h) >"$out/client-input-sha256.txt"
(cd "$here" && sha256sum client-source.py series-reader.py server-series.py) >"$out/client-generators-sha256.txt"
python3 -B "$here/client-source.py" client-source.cpp | tee "$out/client-source.txt"
sha256sum client-source.cpp >"$out/client-derived-sha256.txt"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src" -Imesa/include \
    client-source.cpp -ldl -o client-source
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I"$src" -Imesa/include "$src/iris-client.cpp" -ldl -o client-control
status=0
./client-source draw || status=$?
test "$status" = 77
for mode in --software --depth-software --blend-software --triangle-software --compute-software --check-texture-images --texture-software; do
    timeout 60 "${base[@]}" GALLIUM_DRIVER=llvmpipe ./client-control "$mode" | tee -a "$out/client-sw.txt"
done
test "$(grep -c '^PASS adapter=llvmpipe' "$out/client-sw.txt")" = 7
"${base[@]}" GALLIUM_DRIVER=llvmpipe bash "$here/../../../../tests/run002-iris/check-export.sh" mesa/include | tee "$out/export.txt"
# Regression of the exact consumer-side lifecycle preceding the no-op
# reference. Software EGL only; keep it separate from the Intel shim logs.
tests="$here/../../../../tests/run002-iris"
(cd "$tests" && sha256sum check-exchange-reader-lifecycle.sh exchange-reader-lifecycle.cpp) >"$out/reader-control-sha256.txt"
"${base[@]}" KHRONOS_HEADERS="$PWD/mesa/include" SANITIZE=undefined \
    bash "$tests/check-exchange-reader-lifecycle.sh" | tee "$out/reader-control.txt"
test "$(grep -c '^EXCHANGE_READER .* GPU=NOT_RUN$' "$out/reader-control.txt")" = 12
client_run() {
    local mode=$1 id=$2
    shift 2
    local trace="$out/client-$mode-$id.txt"
    timeout 35 "${base[@]}" "$@" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
        INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
        ./client-source "$mode" 2>"$trace"
    grep -Fx "CLIENT_SOURCE workload=$mode first=$id fence=issued wait=0 gpu=NOT_RUN" "$trace"
    grep -E '^XGL .*ADL-N.*Mesa 25\.3\.6.*\| iris$' "$trace"
    if [[ $mode != compute ]]; then
        python3 -B "$here/draw-layout.py" mesa/src/intel/genxml . "$trace" | tee "$out/$mode-layout-$id.txt"
        if [[ $mode == draw || $mode == texture || $mode == triangle || $mode == blend || $mode == depth ]]; then
            python3 -B "$here/draw-objects.py" mesa/src/intel/genxml . "$trace" \
                | tee "$out/$mode-objects-$id.txt"
            python3 -B "$here/draw-reference.py" . "$trace" >"$out/$mode-reference-$id.txt"
            rm -f state/[0-9]*-[0-9]*
        fi
        rm -f triangle[0-9]*
        return
    fi
    python3 -B "$here/check.py" "$trace"
    python3 -B "$here/layout.py" mesa/src/intel/genxml . "$trace" >"$out/client-layout-$id.txt"
    cmp "$out/compute-layout.txt" "$out/client-layout-$id.txt"
    cmp reference state/5
    cmp seed0/02 state/02
    cmp state/02 state/7
    if [[ $id == 1 ]]; then
        for input in seed0/*; do cmp "$input" "state/$(basename "$input")"; done
    else
        N150_IRIS_REPEAT_INPUTS=1 N150_IRIS_FULL_INPUTS=1 N150_IRIS_CPU_DIR="$PWD" bash "$here/../../../../tests/run002-iris/check-file.sh" \
            >"$out/client-context.txt"
        grep -F '40 complete shim inputs, GPU=NOT_RUN' "$out/client-context.txt"
        grep -Fx 'PASS Iris ioctl 2 opens, 10 RAM jobs, 6 expanded repeats, 24576 words, 324 PTEs, GPU=NOT_RUN' \
            "$out/client-context.txt"
        grep -Fx 'PASS Iris same context full-state repeats, 2 opens, 12 RAM jobs, 30720 words, 396 PTEs, GPU=NOT_RUN' \
            "$out/client-context.txt"
        grep -Fx 'PASS CPU Iris 26 full object inputs through file ioctls, seeds 0 and 65536, GPU=NOT_RUN' \
            "$out/client-context.txt"
    fi
    rm -f batch0 batch1 state/[0-9]*
}
python3 -B "$here/test-primitive.py" mesa/src/intel/genxml
python3 -B "$here/test-draw-objects.py"
mkdir repeat
client_run repeat 1 N150_CAPTURE_DRAW=1 N150_REPEAT_DISPATCH=1
python3 -B "$here/repeat-inputs.py" repeat "$out/client-repeat-1.txt" | tee "$out/repeat-inputs.txt"
client_run compute 1 N150_CAPTURE_INPUTS=1
client_run compute 17 N150_CAPTURE_INPUTS=1 N150_SECOND_CONTEXT=1
for workload in draw texture; do
    client_run "$workload" 1 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1
    client_run "$workload" 17 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_SECOND_CONTEXT=1
    cmp "$out/$workload-layout-1.txt" "$out/$workload-layout-17.txt"
done
# Same environment as iris-client --triangle-iris, before Mesa init.
for pass in 1 2; do
    client_run triangle 1 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 INTEL_DEBUG=noccs,nofc
    client_run triangle 17 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_SECOND_CONTEXT=1 INTEL_DEBUG=noccs,nofc
    cmp "$out/triangle-layout-1.txt" "$out/triangle-layout-17.txt"
    for id in 1 17; do
        for kind in reference objects; do
            file="$out/triangle-$kind-$id.txt"
            if [[ $pass == 1 ]]; then cp "$file" "$file.first"; else cmp "$file" "$file.first"; fi
        done
    done
done
printf 'IRIS_SINGLE_CONTEXT=REPRODUCED iterations=2 first=1,17 ccs=0 fast_clear=0 gpu=NOT_RUN\n'     | tee "$out/triangle.txt"
for pass in 1 2; do
    client_run blend 1 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 INTEL_DEBUG=noccs,nofc
    client_run blend 17 N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_SECOND_CONTEXT=1 INTEL_DEBUG=noccs,nofc
    cmp "$out/blend-layout-1.txt" "$out/blend-layout-17.txt"
    for id in 1 17; do
        for kind in reference objects; do
            file="$out/blend-$kind-$id.txt"
            if [[ $pass == 1 ]]; then cp "$file" "$file.first"; else cmp "$file" "$file.first"; fi
        done
    done
done
python3 -B "$here/triangle-reference.py" "$out" | cmp - "$src/RcsTriangleData.h"
python3 -B "$here/triangle-reference.py" "$out" blend | cmp - "$src/RcsBlendData.h"
for pass in 1 2; do
    for id in 1 17; do
        extra=()
        if ((id==17)); then extra=(N150_SECOND_CONTEXT=1); fi
        client_run depth "$id" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 INTEL_DEBUG=noccs,nofc,nohiz "${extra[@]}"
        for kind in reference objects; do
            file="$out/depth-$kind-$id.txt"
            if [[ $pass == 1 ]]; then cp "$file" "$file.first"; else cmp "$file" "$file.first"; fi
        done
    done
    cmp "$out/depth-layout-1.txt" "$out/depth-layout-17.txt"
done
python3 -B "$here/triangle-reference.py" "$out" depth | cmp - "$src/RcsDepthData.h"
python3 -B "$here/test-depth.py" mesa/src/intel/genxml "$out" | tee "$out/depth-fields.txt"
python3 -B "$here/client-routes.py" "$out" | tee "$out/client-routes.txt"
echo 'IRIS_CLIENT_REFERENCE=PASS SUBMISSION=NOOP RCS_RECEIPTS=0 GPU=NOT_RUN'
# Independent continuation of each writer up to glReadPixels and the
# reader's glFlush. No host wait, completion injection or PBO readback.
for mode in draw texture; do
    trace="$out/client-reader-$mode.txt"
    status=0
    timeout 35 "${base[@]}" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_CAPTURE_READER=1 \
        LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" INTEL_STUB_GPU_DEVICE_ID=46d4 \
        N150_IRIS_TRACE=1 LD_PRELOAD="$shim" ./client-source "$mode" 2>"$trace" || status=$?
    printf 'READER_CAPTURE workload=%s rc=%s GPU=NOT_RUN\n' "$mode" "$status" | tee -a "$out/reader.txt"
    if (( status == 0 )); then
        grep -Fx "CLIENT_SOURCE workload=$mode first=1 fence=issued wait=0 gpu=NOT_RUN" "$trace"
        python3 -B "$here/draw-layout.py" mesa/src/intel/genxml . "$trace" \
            | tee "$out/reader-$mode-layout.txt"
        python3 -B "$here/draw-objects.py" mesa/src/intel/genxml . "$trace" \
            | tee "$out/reader-$mode-objects.txt"
    else
        # The null DRM shim cannot retire a fence. Keep the last request
        # and distinguish a blocking wait from a complete reader trace.
        echo "READER_UNAVAILABLE workload=$mode rc=$status" | tee -a "$out/reader.txt"
    fi
    rm -f triangle[0-9]* state/[0-9]*-[0-9]*
done
# Compare the unchanged shared-client workloads on the same Mesa build,
# without auxiliary compression, then with full 3D state re-emission.
# These are separate observations. Never replace the unmodified reader.
for policy in uncompressed reemit; do
    flags=noccs,nofc
    if [[ $policy == reemit ]]; then flags+=,reemit; fi
    for workload in draw texture; do
        for num in 1 17; do
            extra=()
            if ((num==17)); then extra=(N150_SECOND_CONTEXT=1); fi
            stem="shared-$policy-$workload-$num"
            trace="$out/$stem.txt"
            timeout 35 "${base[@]}" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_CAPTURE_READER=1 \
                INTEL_DEBUG="$flags" "${extra[@]}" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
                INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
                ./client-source "$workload" 2>"$trace"
            grep -Fx "CLIENT_SOURCE workload=$workload first=$num fence=issued wait=0 gpu=NOT_RUN" "$trace"
            python3 -B "$here/reader-state.py" "$trace" . >"$out/$stem-state.txt"
            grep -E '^(CONTEXT|SHARED|READER_PERIOD=)' "$out/$stem-state.txt"
            python3 -B "$here/draw-layout.py" mesa/src/intel/genxml . "$trace" >"$out/$stem-layout.txt"
            rm -f triangle[0-9]* state/[0-9]*-[0-9]*
        done
        cmp "$out/shared-$policy-$workload-1-layout.txt" "$out/shared-$policy-$workload-17-layout.txt"
    done
done
python3 -B "$here/shared-reference.py" "$out" mesa/src/intel/genxml | cmp - "$src/RcsSharedData.h"
# A no-op implementation need not support client waits. Report this case
# independently of the mandatory first-frame observations.
python3 -B "$here/series-reader.py" generate client-source.cpp series-source.cpp
sha256sum series-source.cpp >>"$out/client-derived-sha256.txt"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src" -Imesa/include \
    series-source.cpp -ldl -o series-source
for workload in draw texture; do
    for num in 1 17; do
        extra=()
        if ((num==17)); then extra=(N150_SECOND_CONTEXT=1); fi
        stem="series-$workload-$num"
        trace="$out/$stem.txt"
        status=0
        timeout 35 "${base[@]}" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_CAPTURE_READER=1 \
            INTEL_DEBUG=noccs,nofc "${extra[@]}" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
            INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
            ./series-source "$workload" 2>"$trace" || status=$?
        if ((status==0)); then
            grep -Fx "SERIES_SOURCE workload=$workload first=$num frames=5 wait=shim gpu=NOT_RUN" "$trace"
            python3 -B "$here/series-reader.py" observe "$trace" . >"$out/$stem-state.txt"
            grep -E '^SERIES_METADATA' "$out/$stem-state.txt"
        elif ((status==77)); then
            grep -E '^SERIES_UNAVAILABLE stage=(client_wait|reclaim) .*GPU=NOT_RUN$' "$trace"
        else
            echo "SERIES_FAILURE $workload $num rc=$status" >&2
            exit "$status"
        fi
        rm -f triangle[0-9]* state/[0-9]*-[0-9]*
    done
done
source "$here/server-series.sh"
rm -f series-source.cpp series-source
