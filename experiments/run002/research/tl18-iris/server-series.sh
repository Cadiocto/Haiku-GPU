# SPDX-License-Identifier: MIT
# Sourced after the unmodified client-wait experiment. glWaitSync orders
# the writer against the previous reader. No client wait, map or verdict.
python3 -B "$here/server-series.py" "$src"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src" -Imesa/include \
    server-source.cpp -ldl -o server-source
for workload in draw texture; do
    for num in 1 17; do
        extra=()
        if ((num==17)); then extra=(N150_SECOND_CONTEXT=1); fi
        stem="server-$workload-$num"
        trace="$out/$stem.txt"
        timeout 35 "${base[@]}" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 N150_CAPTURE_READER=1 \
            INTEL_DEBUG=noccs,nofc "${extra[@]}" LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
            INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
            ./server-source "$workload" 2>"$trace"
        grep -Fx "SERVER_SOURCE workload=$workload first=$num enqueued=5 wait=server gpu=NOT_RUN" "$trace"
        python3 -B "$here/series-reader.py" server "$trace" . >"$out/$stem-state.txt"
        grep -E '^SERVER_METADATA' "$out/$stem-state.txt"
        rm -f triangle[0-9]* state/[0-9]*-[0-9]*
    done
done
rm -f SeriesExchange.h server-source.cpp server-source
