#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
d=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$d/../.." && pwd)
app="$root/experiments/run002/app_server"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for name in Window Application Bitmap Region Screen View; do
    printf '#include "desktop-kit.h"\n' > "$work/$name.h"
done
printf '#include "desktop-kit.h"\n#include "ports-kit.h"\n' > "$work/OS.h"
touch "$work/fs_info.h" "$work/image.h"
python3 -B "$d/fixture.py" "$work/desktop-kit.h"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
    -O2 -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -no-pie \
    -I"$work" -I"$d/../run002-tl18-desktop" -I"$app/../render" \
    "$app/N150DesktopRun.cpp" -o "$work/view"
python3 -B "$d/check.py" "$work" "$@"
