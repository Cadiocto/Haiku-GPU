#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
d=$(cd "$(dirname "$0")" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
base=experiments/run002/pci
python3 -B - "$base/NativePciLease.inc" "$tmp/sample.inc" <<'PY'
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
a=s.index('bool n150ConfigTarget(')
b=s.index('status_t n150AcquireConfig(')
c=s.index('bool n150CheckConfig(')
d=s.index('status_t n150ReleaseConfig(')
if not a<b<c<d: raise SystemExit("unknown source layout")
Path(sys.argv[2]).write_text(s[a:b]+s[c:d])
PY
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$tmp" -I"$base" "$d/config.cpp" -o "$tmp/t"
"$tmp/t"
