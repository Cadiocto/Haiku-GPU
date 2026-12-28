#!/bin/bash
# SPDX-License-Identifier: MIT
# Run only against the pinned and patched disposable libva core.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "${1:?staged libva directory}" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
"${CC:-cc}" -shared -fPIC -O2 -DHAVE_SECURE_GETENV \
	-DSYSCONFDIR="\"$tmp\"" -DVA_DRIVERS_PATH="\"$tmp\"" \
	-I"$src" -I"$src/va" "$src"/{va.c,va_compat.c,va_str.c,va_trace.c,va_renku.c} \
	-Wl,-soname,libva.so.2 -Wl,--version-script,"$src/va/libva.syms" -Wl,--wrap=ioctl -ldl -o libva.so.2
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all
	-I"$src" -I"$here/../../render")
"${CXX:-g++}" "${flags[@]}" -fPIC -shared -fno-exceptions -fno-rtti \
	"$here/renku_iHD.cpp" -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
"${CXX:-g++}" "${flags[@]}" "$here/../../../../tests/run002_va_loader.cpp" \
	-Wl,--export-dynamic-symbol=__wrap_ioctl ./libva.so.2 -Wl,-rpath,"$tmp" -o test
LIBVA_DRIVER_NAME=invalid LIBVA_DRIVERS_PATH="$tmp/invalid" LD_LIBRARY_PATH="$tmp" ./test
