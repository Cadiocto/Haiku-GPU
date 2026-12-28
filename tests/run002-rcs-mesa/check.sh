#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux host only. Supply Mesa 26.3.0 source, no compiled driver required.
set -euo pipefail
[[ $# == 1 ]] || { echo "usage: $0 MESA_SOURCE" >&2; exit 2; }
src=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
rcs=$(realpath "$here/../../experiments/run002/rcs")
gen="$src/src/intel/genxml"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(cd "$src" && sha256sum -c --quiet "$here/mesa.sha256")
(cd "$rcs" && echo '3ecf84c03d987878d169a00ba05d00419cc220c7c16d524ec88c422fcf2a203e  RcsDrawGenerated.h' | sha256sum -c)
python3 -B "$gen/gen_pack_header.py" --pack "$gen/gen120.xml" > "$tmp/gen120_pack.h"
flags=(-O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all)
"${CC:-cc}" -std=gnu11 "${flags[@]}" -DHAVE_ENDIAN_H -I"$tmp" -I"$gen" \
	-I"$src/include" -I"$src/src" -c "$here/mesa.c" -o "$tmp/mesa.o"
"${CXX:-c++}" -std=c++17 "${flags[@]}" -I"$rcs" "$here/compare.cpp" \
	"$rcs"/{RcsStage,RcsContext}.cpp "$tmp/mesa.o" -o "$tmp/compare"
"$tmp/compare" "$tmp/image.bin"
(cd "$tmp" && sha256sum gen120_pack.h image.bin)
check=(python3 -B "$rcs/check_image.py" "$src" --proof)
"${check[@]}" "$tmp/image.bin" 3 0x13579bdf 0x2468ace0
# Mutate one bit in each critical region. Distinguish an expected assertion
# from a missing argument, I/O error, or interpreter failure.
python3 -B - "$tmp" <<'PY'
from pathlib import Path
import sys
tmp=Path(sys.argv[1])
raw=(tmp/'image.bin').read_bytes()
for name,word,bit in [('noop',7,0),('ggtt',318,24),('nonce',322,0),
                      ('shader',4096,0),('receipt',7168,0),('padding',330,0)]:
    image=bytearray(raw)
    image[4*word+bit//8]^=1<<(bit%8)
    (tmp/(name+'.bad')).write_bytes(image)
PY
for name in noop ggtt nonce shader receipt padding; do
	if "${check[@]}" "$tmp/$name.bad" 3 0x13579bdf 0x2468ace0 > "$tmp/result" 2>&1; then
		echo "unexpectedly accepted $name" >&2
		exit 1
	fi
	grep -q '^AssertionError' "$tmp/result" || { cat "$tmp/result" >&2; exit 1; }
	echo "PASS rejected $name"
done
