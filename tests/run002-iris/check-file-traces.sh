#!/bin/bash
# SPDX-License-Identifier: MIT
# Actual file-layer metadata from a CPU reference, never command execution.
set -euo pipefail
ulimit -c 0
[[ $# == 1 ]] || { echo "usage: $0 IRIS_CAPTURE_DIRECTORY" >&2; exit 2; }
root=$(realpath -e "$1")
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize="${SANITIZE:-undefined}" \
    -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -I"$d/kernel" -I"$d" -I"$d/rcs" \
    -Itests/run002-buffer-lab -Itests/run002-mock "$t/file.cpp" -o "$w/file"
python3 -B "$t/replay-file-traces.py" "$root" "$w/file"
