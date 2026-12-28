#!/bin/bash
# SPDX-License-Identifier: MIT
# Run from the repository root on Linux x86_64.
set -euo pipefail
cd experiments/run002/integration
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
echo 'Host check on staged app_server sources'
g++ --version|head -1
python3 -B - "$work" <<'PY'
from pathlib import Path
import sys
import stage
stage.copy_sources(Path(sys.argv[1]), stage.sources())
PY
comp="$work/src/add-ons/kernel/generic/n150_components"
drawing="$work/src/servers/app/drawing"
cxx=(g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-sanitize-recover=all -I"$comp" -I"$drawing")
for san in undefined address,undefined; do
    for mode in default scalar; do
        options=(); if [[ $mode == scalar ]]; then options+=(-U__SSE2__); fi
        printf 'sanitizer=%s mode=%s\n' "$san" "$mode"
        "${cxx[@]}" -fsanitize="$san" "${options[@]}" GuardedDesktopCheck.cpp "$drawing"/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/guarded-desktop"
        ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 "$work/guarded-desktop"
    done
done
ulimit -c 0
sed 's/if (cursor) {/if (false \&\& cursor) {/' "$drawing"/N150ScreenDamage.cpp > "$work/skip-cursor.cpp"
"${cxx[@]}" -fsanitize=undefined GuardedDesktopCheck.cpp "$drawing/N150TiledRenderer.cpp" "$work/skip-cursor.cpp" -o "$work/mutant"
python3 -B - "$work/mutant" <<'PY'
import signal, subprocess, sys
run = subprocess.run([sys.argv[1]])
assert run.returncode == -signal.SIGSEGV, run.returncode
print('PASS negative control in disposable staged copy: omitting cursor exclusion faults on a protected row (SIGSEGV)')
PY
