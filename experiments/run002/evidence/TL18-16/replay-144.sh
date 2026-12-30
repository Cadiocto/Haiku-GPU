#!/bin/bash
# SPDX-License-Identifier: MIT
# Read-only regression. Input is the native directory from evidence 18239349698.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
native=$(realpath -e "${1:?native directory from build 144}")
(cd "$native" && sha256sum -c "$here/144.sha256")
rc=0
result=$(python3 -B "$here/../../../../tests/run002_native_stack.py" "$native" 2>&1) || rc=$?
printf '%s\n' "$result"
test "$rc" = 2
grep -Fxq 'NATIVE_BCS0_STACK_AUDIT=FAIL: unbounded computed branch' <<<"$result"
echo 'OLD_144_REPRODUCED=YES OLD_NATIVE_AUDIT=FAIL GPU=NOT_RUN'
