#!/bin/bash
# SPDX-License-Identifier: MIT
# Supply the staged libva 2.22 headers and optionally its host .so directory.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
va=$(cd "${1:?pass libva headers directory}" && pwd)
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
lib=(-l:libva.so.2)
if [[ $# == 2 ]]; then
	base=$(cd "$2" && pwd)
	lib=("$base/libva.so.2" -Wl,-rpath,"$base")
fi
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all -isystem "$va" "$here/../../../tests/run002_va_vld.cpp" \
	"${lib[@]}" -o "$work/vld"
"$work/vld"
