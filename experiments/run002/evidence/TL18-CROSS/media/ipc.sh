#!/bin/bash
# SPDX-License-Identifier: MIT
# Compile and exercise the real v1 client in a temporary directory.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
src=$(realpath -e "${1:?Renku checkout}/experiments/run002/media")
if [[ -n ${2:-} ]]; then
    sdk=$(realpath -e "$2")
    flags=(-isystem "$sdk")
else
    flags=()
fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
dir=experiments/run002/media
mkdir -p "$dir"
cp "$src"/Run002Stream{Client,Wire}.h "$dir"
(cd "$dir" && sha256sum -c - <<'SUM'
0b9d79d391e1b69209ba30ad7d1dbca0ba980d7d6cf892ce02bab8e604b4888e  Run002StreamClient.h
b68c02bee8e2c6dbf9c288127aae99c848b83b8067d6ca360ab63ac3c1135e1c  Run002StreamWire.h
SUM
)
for prior in 1 0; do
    if [[ $prior == 0 ]]; then
        patch --fuzz=0 --batch -p1 < "$here/reject-invalid-surface.patch"
    fi
    g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
       -fno-sanitize-recover=all -I"$dir" "${flags[@]}" -DEXPECT_PRIOR=$prior \
       -DN150_TEST_STREAM_PROGRAM="\"$scratch/client\"" "$here/ipc.cpp" -l:libavutil.so.59 -o client
    ./client
done
