#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:quarantine_size_mb=32}
tests=$(cd "$(dirname "$0")" && pwd)
core=$(realpath -e "$tests/../../experiments/run002")
va=$(realpath -e "${1:?libva 2.22 include root}")
root=$(realpath -e "${N150_TILE_AVP_REFERENCE:?Intel media-driver source root}")
anv=$(realpath -e "${N150_MESA_TABLES:?Mesa src/intel/vulkan}")
vdbox=$(realpath -e "${N150_INTEL_TILES:?Intel Gen12 vdbox directory}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
python3 "$tests/avp-reference.py" "$root" "$anv"
hw=$vdbox/mhw_vdbox_avp_hwcmd_g12_X
[[ $(git hash-object "$hw.h") == abb88b4b5f346b97f25e379942371f24fa0cdd6e ]]
[[ $(git hash-object "$hw.cpp") == f38b3f8ca82964c161f1815395a7f7f2939e89f0 ]]
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -I. -isystem "$va" -isystem "$vdbox"
    -I"$tests/../run002-mock" -I"$core" -I"$core"/{kernel,render,media}
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
"${CXX:-g++}" "${flags[@]}" -c "$hw.cpp" -o hw.o
"${CXX:-g++}" "${flags[@]}" -no-pie "$tests/image.cpp" -o image
./image
"${CXX:-g++}" "${flags[@]}" -no-pie "$tests/av1-linear.cpp" -o linear
./linear
for variant in native model; do
    if [[ $variant == model ]]; then flags+=(-DN150_TILE_OWNER_TEST); fi
    "${CXX:-g++}" "${flags[@]}" -no-pie "$tests/avp-proof.cpp" hw.o -o "$variant"
    ./"$variant"
done
