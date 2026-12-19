#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
if [[ $# != 2 ]]; then
	echo "usage: $0 TOOLCHAIN_ROOT OUTPUT.o" >&2
	exit 2
fi
root=$(cd "$1" && pwd)
source_dir=$(cd "$(dirname "$0")" && pwd)
sdk="$root/system/develop"
cxx="$root/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++"
flags=(-isystem "$sdk/headers" -isystem "$sdk/headers/posix" -isystem "$sdk/headers/os")
for area in drivers kernel storage support; do
	flags+=(-isystem "$sdk/headers/os/$area")
done
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
for source in PinnedCopyMemory BcsDispatch CopyJob rcs/RcsStage; do
	"$cxx" -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
		-D_KERNEL_MODE "${flags[@]}" -c "$source_dir/$source.cpp" -o "$temp/${source##*/}.o"
done
"$root/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-ld" -r \
	"$temp/PinnedCopyMemory.o" "$temp/BcsDispatch.o" "$temp/CopyJob.o" "$temp/RcsStage.o" -o "$2"
