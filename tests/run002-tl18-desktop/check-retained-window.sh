#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for file in Application Bitmap Message Messenger OS Screen View Window; do
    : > "$tmp/$file.h"
done
"${CXX:-g++}" -std=gnu++17 -Wall -Wextra -Wshadow -Werror -fno-exceptions -fno-rtti \
    -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie \
    -I"$tmp" -I"$here" -I"$here/../../experiments/run002/app_server" \
    "$here/retained-window.cpp" -pthread -o "$tmp/model"
"$tmp/model"
