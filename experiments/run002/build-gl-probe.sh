#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
if [[ $# != 2 ]]; then
	echo "usage: $0 TOOLCHAIN_ROOT OUTPUT" >&2
	exit 2
fi
root=$(cd "$1" && pwd)
source_dir=$(cd "$(dirname "$0")" && pwd)
sdk="$root/system/develop"
cxx="$root/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++"
flags=(-isystem "$sdk/headers" -isystem "$sdk/headers/posix" -isystem "$sdk/headers/os")
for area in app interface support opengl kernel storage translation game drivers add-ons/graphics; do
	flags+=(-isystem "$sdk/headers/os/$area")
done
"$cxx" -std=c++17 -fno-exceptions -Wall -Wextra -Werror "${flags[@]}" -B"$sdk/lib/" \
	-L"$sdk/lib" -Wl,-rpath-link,"$sdk/lib" -Wl,-rpath-link,"$root/system/lib" \
	"$source_dir/gl_probe.cpp" -o "$2" -lGL -lbe
