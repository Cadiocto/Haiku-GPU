#!/usr/bin/env bash
# Linux x86_64 regression suite. Uses the software GL driver and test providers.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
kit=$(cd "$(dirname "$0")/.." && pwd)
if [[ -n ${TL17_KIT:-} ]]; then kit=$TL17_KIT; fi
[[ -f $kit/reference/actions.json ]] || { echo "Run the script from the extracted kit or set TL17_KIT to its absolute path." >&2; exit 2; }
inputs=$kit/reference/host
export KHRONOS_HEADERS=$inputs/khronos
export LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true
cd "${1:-$kit/snapshot}"
base=experiments/run002
check_renku_host() {
    echo "RUN $*"
    bash "$@"
    echo "PASS Linux host $1"
}
check_renku_host "$base/media/test-media-query.sh"
check_renku_host "$base/media/test-va-vld.sh" "$inputs/libva"
check_renku_host "$base/media/test-avc-idr.sh" "$inputs/libva" --host-ffmpeg7 "$inputs/ff-sdk"
check_renku_host tests/run002-rcs-dma/check.sh
check_renku_host "$base/rcs/test-gl-exchange.sh"
check_renku_host tests/run002-mesa-present/check.sh
check_renku_host tests/run002-mesa-present/check.sh --scalar
export CPATH="$KHRONOS_HEADERS${CPATH:+:$CPATH}"
check_renku_host "$base/research/tl17-window/present/check.sh"
check_renku_host "$base/research/tl17-window/present/check-avframe.sh" "$inputs/ff-sdk"
echo 'PASS software only. Iris, VCS and display NOT_RUN.'
