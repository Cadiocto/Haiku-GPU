#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -Itests/run002-vcs-owner -Itests/run002-mock
 -I"$d" -DN150_DESKTOP_SESSION -I"$d/boot" -I"$d/owner" -I"$d/kernel" -I"$d/render" -I"$d/media"
 -Itests/run002-buffer-lab -Itests/run002-tiled -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1)
tile_sources=()
if [[ -n ${N150_TILE_VA:-} && -n ${N150_MESA_TABLES:-} ]]; then
    flags+=(-DN150_TILE_OWNER_TEST -DN150_DESKTOP_TILE_FILE -isystem "$N150_TILE_VA" -isystem "$N150_MESA_TABLES")
    tile_sources+=("$d/media/NativeTileDefaults.cpp")
fi
"${CXX:-g++}" "${flags[@]}" tests/run002-vcs-owner/selection.cpp -o "$tmp/selection"
"$tmp/selection"
# The in-kernel picture must compile separately from the fd session,
# including with the host's reduced freestanding C library headers.
"${CXX:-g++}" "${flags[@]}" -ffreestanding -fno-exceptions -fno-rtti -mno-red-zone \
 -Wframe-larger-than=768 -DN150_DESKTOP_VCS -x c++ -c -o "$tmp/picture.o" - <<'CPP'
#include "NativeVcsPicture.h"
#include "NativeVcsPrediction.h"
#include "hevc/NativeHevcProbe.h"
#ifdef N150_DESKTOP_TILE_FILE
#include "NativeVp9Probe.h"
extern "C" status_t test_avp(n150_media::NativeAv1Probe& probe)
{
	return probe.step();
}
extern "C" status_t test_vp9(n150_media::NativeVp9Probe& probe)
{
	return probe.step();
}
#endif
extern "C" status_t test_hcp(n150_media::NativeHevcProbe& probe)
{
	return probe.step();
}
extern "C" status_t test_prediction(uint64_t e,uint32_t serial,uint32_t& n,uint32_t& y,uint32_t& uv)
{
	return n150_media::runVcsPrediction(e,serial,n,y,uv);
}
extern "C" status_t test_picture(uint64_t e,uint32_t serial,uint32_t& y,uint32_t& uv)
{
	return n150_media::runVcsPicture(e,serial,y,uv);
}
CPP
nm -u "$tmp/picture.o" > "$tmp/symbols"
if grep -E 'user_memcpy|get_module|put_module|malloc|free' "$tmp/symbols"; then
    echo 'Unexpected user copy, extra owner or C heap dependency in direct IDR object' >&2
    exit 1
fi
echo 'PASS freestanding kernel IDR object, no user copy or module lookup'
"${CXX:-g++}" "${flags[@]}" -g -fsanitize="${SANITIZE:-undefined}" \
 -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -DN150_VCS_PEER_TEST \
 tests/run002-vcs-owner/main.cpp "$d/kernel/"{NativeVtdImage,NativeVcsEngine,NativeCache}.cpp "${tile_sources[@]}" -o "$tmp/test"
"$tmp/test"
N150_INACTIVE_GGTT_TEST=1 "$tmp/test"
N150_INACTIVE_GGTT_TEST=1 "$tmp/test" sequence 18
echo 'PASS VCS GGTT v4 nonzero originals, neighbours and repeated IP turn'
"$tmp/test" pool3
"$tmp/test" pool4
"$tmp/test" pool-cold
for scenario in {0..17}; do "$tmp/test" sequence "$scenario"; done
echo 'PASS kernel AVC IDR/P/P 18 scenarios, roots 0/1/0, exact GGTT return, prior ring drift, NV12=CPU_fixture VCS=NOT_RUN'
"$tmp/test" sequence 18
"$tmp/test" sequence 19
"$tmp/test" sequence 20
"$tmp/test" sequence 21
if ((${#tile_sources[@]})); then
    for scenario in {42..58}; do "$tmp/test" sequence "$scenario"; done
fi
for scenario in {22..41}; do "$tmp/test" sequence "$scenario"; done
if [[ ${N150_TEST_LONG_VCS:-0} == 1 ]]; then N150_VCS_LONG=1 "$tmp/test" sequence 22; fi
echo 'PASS repeated IP turns and changed STOP rejection, VCS=NOT_RUN'
for scenario in 1 2 3 4 5 6 7 8; do "$tmp/test" "$scenario"; done
echo 'PASS VD0 close scenarios=8 no-LOAD, drift, revoked lease, pin refusal, release failure VCS=NOT_RUN'
for scenario in {9..23}; do "$tmp/test" "$scenario"; done
echo 'PASS kernel IDR scenarios=15 Work=retained WAIT=bounded CPU_TileY=fixture Y=6912 UV=3456 unbind=checked VCS=NOT_RUN'
python3 -B tests/run002-vcs-owner/hevc-sequence.py
python3 -B tests/run002-vcs-owner/vp9-sequence.py
python3 -B tests/run002-vcs-owner/av1-sequence.py
python3 -B tests/run002-vcs-owner/receipt.py
python3 -B tests/run002-vcs-owner/legacy.py
