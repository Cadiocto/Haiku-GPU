#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
sdkroot=$(cd "${1:?pass pinned OCI root}" && pwd)
ffpkg=$(cd "${2:?pass extracted FFmpeg runtime and devel packages}" && pwd)
output=${3:?pass output file}
here=$(cd "$(dirname "$0")" && pwd)
sdk="$sdkroot/system/develop"
ffheaders=$(find "$ffpkg/develop/headers" -path '*/libavcodec/avcodec.h' -print -quit)
test -n "$ffheaders"
ffheaders=$(dirname "$(dirname "$ffheaders")")
fflib=$(find "$ffpkg/develop/lib" -name 'libavcodec.so' -print -quit)
test -n "$fflib"
fflib=$(dirname "$fflib")
"$sdkroot/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++" -std=c++17 -Wall -Wextra -Werror \
	-isystem "$sdk/headers" -isystem "$sdk/headers/posix" -isystem "$sdk/headers/os" -isystem "$sdk/headers/os/support" \
	-isystem "$ffheaders" -B"$sdk/lib/" -L"$sdk/lib" -L"$fflib" \
	-Wl,-rpath-link,"$sdk/lib" -Wl,-rpath-link,"$sdkroot/system/lib" \
	-Wl,-rpath-link,"$ffpkg/lib" -Wl,--allow-shlib-undefined \
	"$here/codec-capabilities.cpp" -lavcodec -lavutil -o "$output"
