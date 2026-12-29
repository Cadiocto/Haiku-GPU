#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -DN150_DESKTOP_VCS \
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -no-pie \
    -Itests/run002-mmio-mock -Iexperiments/run002 tests/run002_native_cache_policy.cpp \
    experiments/run002/kernel/NativeCachePolicy.cpp -o "$work/cache"
"$work/cache"
python3 -B tests/run002-tl18/vd0-observation.py
