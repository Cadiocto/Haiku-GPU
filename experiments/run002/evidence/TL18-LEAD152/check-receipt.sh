#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(realpath "$1")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
touch "$tmp/fs_info.h" "$tmp/image.h" "$tmp/OS.h"
echo "inline int64_t system_time(){ return porttest::tick; }" > "$tmp/OS.h"
g++ -DB_OK=0 -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -include initializer_list -include tests/run002-tl18-desktop/ports-kit.h -I"$tmp" -Iexperiments/run002/app_server -Iexperiments/run002/render tests/run002-tl18-desktop/qualification.cpp -o "$tmp/receipt"
"$tmp/receipt"
