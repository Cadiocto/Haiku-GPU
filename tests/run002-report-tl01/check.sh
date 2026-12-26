#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# From the project root. Optional argument selects one case for mutation tests.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002
tests=tests/run002-report-tl01
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
    -fno-sanitize-recover=all -I"$base" -I"$base/kernel" -I"$base/owner" \
    "$base/kernel/n150-candidate-report.cpp" "$tests/cli.cpp" \
    -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$tmp/cli"
python3 -B "$tests/check.py" "$tmp/cli" "$@"
if [[ $# -eq 0 ]]; then
    "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined \
        -fno-sanitize-recover=all -I"$base" -I"$base/kernel" -I"$base/owner" \
        "$base/kernel/n150-candidate-report.cpp" "$tests/timeline.cpp" \
        -Wl,--wrap=open,--wrap=close,--wrap=ioctl,--wrap=write,--wrap=sleep,--wrap=clock_gettime \
        -o "$tmp/timeline"
    python3 -B "$tests/timeline.py" "$tmp/timeline"
fi
