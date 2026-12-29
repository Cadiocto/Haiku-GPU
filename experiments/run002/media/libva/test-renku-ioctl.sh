#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the exact C++ wrapper from the pinned SDK without executing a
# guest binary. This is supplementary to the native DSO link and nm audit.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
posix=$(cd "${1:?RenkuOS export}/headers/posix" && pwd)
sdk=$(cd "${2:?staged libva}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
test "$(git hash-object "$posix/unistd.h")" = 5a2ef1a9053403311fed73efe915b4839ebfa556
test "$(git hash-object "$posix/sys/ioctl.h")" = fbf34aabf5a65e98c00280da5bef1cd31dd44e80
mkdir -p "$tmp/sys"
cp "$posix/sys/ioctl.h" "$tmp/sys/"
python3 -B - "$posix/unistd.h" "$tmp/unistd.h" <<'PY'
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:])
s=a.read_text()
proto=s[s.index('extern int\t\t__ioctl('):].splitlines()[0]
entry=s.index('inline int\nioctl(',s.index(proto))
b.write_text('#pragma once\n#include <sys/types.h>\nextern "C" {\n'+proto+'\n'
             +s[entry:s.index('\n}',entry)+2]+'\n}\n')
PY
cxx=("${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fno-exceptions
    -fno-rtti -fPIC -I"$tmp" -I"$sdk" -I"$here" -I"$here/../../render")
sed '/^#include <unistd.h>/d' "$here/renku_iHD.cpp" > "$tmp/missing.cpp"
if "${cxx[@]}" -c "$tmp/missing.cpp" -o "$tmp/missing.o" 2>"$tmp/error"; then
    echo 'negative control compiled unexpectedly' >&2
    exit 1
fi
test "$(grep -c 'error: .*ioctl.*not declared' "$tmp/error")" -eq 2
"${cxx[@]}" -c "$here/renku_iHD.cpp" -o "$tmp/driver.o"
nm -u "$tmp/driver.o" > "$tmp/undef"
grep -E ' U __ioctl$' "$tmp/undef"
if grep -E ' U ioctl$' "$tmp/undef"; then exit 1; fi
echo 'PASS two missing declarations reproduced, C++ SDK wrapper emits __ioctl, host object only'
