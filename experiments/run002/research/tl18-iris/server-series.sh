# SPDX-License-Identifier: MIT
# Sourced after the unmodified client-wait experiment. glWaitSync orders
# the writer against the previous reader. No client wait, map or verdict.
python3 -B "$here/server-series.py" "$src"
sha256sum SeriesExchange.h server-source.cpp | sed "s/  /  five\//" >>"$out/client-derived-sha256.txt"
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

# Independent full-client runs. Only traces and sparse, checked constants
# leave this directory. The private shim never saves writable BOs in this mode.
(
    test ! -e /dev/dri && test ! -L /dev/dri || exit 77
    python3 -B "$here/server-series.py" "$src" --sixteen
    sha256sum SeriesExchange.h server-source.cpp | sed "s/  /  sixteen\//" >>"$out/client-derived-sha256.txt"
    g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src" -Imesa/include \
        server-source.cpp -ldl -o server-source
    program=$PWD/server-source
    # Compare Haiku-style image allocation and upload renewal separately
    # from reemit/cold setup. Server waits are still Linux no-op controls.
    for policy in uncompressed reemit cold cold-separated cold-renew storage-renew; do
        flags=noccs,nofc
        if [[ $policy != uncompressed && $policy != storage-renew ]]; then flags+=,reemit; fi
        for workload in draw texture; do
            for num in 1 17; do
                extra=()
                if ((num==17)); then extra=(N150_SECOND_CONTEXT=1); fi
                if [[ $policy == cold* ]]; then extra+=(N150_COLD_SERIES=1); fi
                if [[ $policy == cold-* ]]; then extra+=(N150_SEPARATE_IMAGES=1); fi
                if [[ $policy == cold-renew ]]; then extra+=(N150_RENEW_UPLOADS=1); fi
                if [[ $policy == storage-renew ]]; then
                    extra+=(N150_STORAGE_RENEW=1 N150_SEPARATE_IMAGES=1 N150_RENEW_UPLOADS=1)
                fi
                stem="server16-$policy-$workload-$num"
                trace="$out/$stem.txt"
                (
                    scratch=$(mktemp -d "$PWD/server16.XXXXXXXX")
                    trap 'rm -rf -- "$scratch"' EXIT
                    cd "$scratch"
                    mkdir state
                    timeout 45 "${base[@]}" N150_CAPTURE_DRAW=1 N150_CAPTURE_CONTEXTS=1 \
                        N150_CAPTURE_READER=1 N150_SERVER16=1 INTEL_DEBUG="$flags" "${extra[@]}" \
                        LD_LIBRARY_PATH="$lib" LIBGL_DRIVERS_PATH="$lib/dri" \
                        INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 LD_PRELOAD="$shim" \
                        "$program" "$workload" 2>"$trace"
                    if [[ $policy == storage-renew ]]; then
                        if grep -q '^SERVER_COLD_PREFIX ' "$trace"; then exit 1; fi
                    fi
                    python3 -B "$here/server-reader.py" "$trace" . "$workload" "$num" >"$out/$stem-state.txt"
                    grep -E '^SERVER16_METADATA ' "$out/$stem-state.txt"
                )
            done
        done
    done
    python3 -B "$here/series-state.py" "$out" mesa/src/intel/genxml --cold | tee "$out/server16-comparison.txt"
    python3 -B "$here/image-storage.py" "$out" mesa/src/intel/genxml --compare | tee "$out/server16-storage.txt"
    bash "$here/../../../../tests/run002-iris/check-file-traces.sh" "$out" | tee "$out/server16-file-replay.txt"
    # The final artifact manifest is written after capture. Use a private
    # list for the in-flight comparison, then discard the temporary copies.
    (
        subset=$(mktemp -d "$PWD/roles.XXXXXXXX")
        trap 'rm -rf -- "$subset"' EXIT
        cp "$out"/server16-{storage,cold}-renew-{draw,texture}-{1,17}{,-state}.txt "$subset/"
        (cd "$subset" && sha256sum *.txt > SHA256SUMS)
        bash "$here/../../../../tests/run002-iris/check-shared-series.sh" "$subset" \
            | tee "$out/server16-pixels.txt"
    )
    source "$here/panel-series.sh"
    rm -f SeriesExchange.h server-source.cpp server-source
)
