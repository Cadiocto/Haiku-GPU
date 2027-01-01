# SPDX-License-Identifier: MIT
# Sourced after the regular storage and cold series. Only metadata leaves
# this worktree. No snapshots of the large panel buffers or commands.
test ! -e /dev/dri && test ! -L /dev/dri || exit 77
python3 -B "$here/panel-source.py" "$src"
sha256sum panel-source.cpp SeriesExchange.h >>"$out/client-derived-sha256.txt"
(cd "$here" && sha256sum panel-source.py panel-series.sh panel-metadata.c panel-report.py test-panel-report.py) >>"$out/client-generators-sha256.txt"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function -I"$src" -Imesa/include \
    panel-source.cpp -ldl -o panel-source
rc=0
./panel-source panel || rc=$?
test "$rc" = 77
python3 -B "$here/test-panel-report.py" "$out"
program=$PWD/panel-source
(
    scratch=$(mktemp -d "$PWD/panel.XXXXXXXX")
    trap 'rm -rf -- "$scratch"' EXIT
    cd "$scratch"
    timeout 90 "${base[@]}" N150_PANEL_METADATA=1 N150_CAPTURE_CONTEXTS=1 \
        N150_CAPTURE_READER=1 N150_SERVER16=1 N150_STORAGE_RENEW=1 N150_RENEW_UPLOADS=1 \
        N150_SEPARATE_IMAGES=1 INTEL_DEBUG=noccs,nofc LD_LIBRARY_PATH="$lib" \
        LIBGL_DRIVERS_PATH="$lib/dri" INTEL_STUB_GPU_DEVICE_ID=46d4 N150_IRIS_TRACE=1 \
        LD_PRELOAD="$shim" "$program" panel 2>"$out/panel-reopen.txt"
    test -z "$(ls -A)"
)
python3 -B "$here/panel-report.py" "$out/panel-reopen.txt" | tee "$out/panel-summary.txt"
rm -f panel-source panel-source.cpp
