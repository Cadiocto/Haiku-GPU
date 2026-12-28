#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
here=$(cd "$(dirname "$0")" && pwd -P)
export TMPDIR=$(realpath -e "${2:?model output directory}")
cd "${1:?clean clone with history}"
test "$(git rev-parse HEAD)" = 1c27f76876d6bebe95b9ebdfbf89f17232224695
test -z "$(git status --porcelain)"
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined
    -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -Itests/run002-mock -Iexperiments/run002)
"${cxx[@]}" -ffunction-sections -Wl,--gc-sections "$here/check-pair.cpp" \
    experiments/run002/PinnedCopyMemory.cpp -o "$TMPDIR/pair"
"$TMPDIR/pair"
"${cxx[@]}" tests/run002_csb.cpp -o "$TMPDIR/csb"
"$TMPDIR/csb"
"${cxx[@]}" tests/run002_dispatch.cpp experiments/run002/BcsDispatch.cpp -o "$TMPDIR/dispatch"
"$TMPDIR/dispatch"
"${cxx[@]}" -pthread tests/run002_job.cpp experiments/run002/{CopyJob,PinnedCopyMemory,BcsDispatch}.cpp -o "$TMPDIR/job"
"$TMPDIR/job"
test -z "$(git status --porcelain)"
echo 'PASS ASan + UBSan paired verifier, CSB, dispatch and job model. No LSan or hardware.'
