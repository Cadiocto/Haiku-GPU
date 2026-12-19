#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
src=$(cd "${1:?pass staged n150_va source directory}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CC:-cc}" -shared -fPIC -O2 -DHAVE_SECURE_GETENV \
	-DSYSCONFDIR='"/tmp/n150-vatest-settings"' -DVA_DRIVERS_PATH='"/tmp/n150-vatest-drivers"' \
	-I"$src" -I"$src/va" "$src"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
	-Wl,-soname,libva.so.2 -Wl,--version-script,"$src/va/libva.syms" -ldl -o "$tmp/libva.so.2"
"${CXX:-c++}" -I"$src" "$src/n150-va-core-smoke.cpp" "$tmp/libva.so.2" -Wl,-rpath,"$tmp" -o "$tmp/test"
"$tmp/test"
