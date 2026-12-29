#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
d=$(cd "$(dirname "$0")" && pwd)
app=$(cd "$d/../../experiments/run002/app_server" && pwd)
os=$(cd "${1:?RenkuOS pin or TL18 reference/host/os-parts}" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# Sparse 27-file benchmark fixture. The full desktop is covered by live-inputs.py.
export TL18_PROFILE=0
while read -r hash path; do
    mkdir -p "source/$(dirname "$path")"
    cp "$os/$path" "source/$path"
done < "$d/../run002-m2-desktop/pinned.git"
cp "$os/src/servers/app/Jamfile" source/src/servers/app/
python3 -B "$app/../boot/stage-live-desktop.py" source desktop.sha256
python3 -B "$app/stage-desktop-session.py" source desktop.sha256
python3 -B "$app/stage-desktop-run.py" source desktop.sha256
(cd source && sha256sum --quiet -c ../desktop.sha256)
if python3 -B "$app/stage-desktop-run.py" source desktop.sha256 2>/dev/null; then exit 1; fi
unit=source/src/servers/app
# A full pinned checkout is present in Actions. The smaller handoff
# bundle contains a source subset and lacks the Interface Kit headers.
if [[ -f "$os/headers/os/interface/View.h" || ${GITHUB_ACTIONS:-} == true ]]; then
    bash "$d/../run002-bview/check-headers.sh" "$os" "$unit"
fi
bash "$d/../run002-bview/check.sh" "$os"
grep -Fq 'Application n150_desktop_run : N150DesktopRun.cpp' "$unit/Jamfile"
for name in Window Application Bitmap Region Screen View; do
    printf '#include "desktop-kit.h"\n' > "$name.h"
done
printf '#include "desktop-kit.h"\n#include "ports-kit.h"\n' > OS.h
touch fs_info.h image.h
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fno-exceptions -fno-rtti \
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -no-pie \
    -I. -I"$d" -I"$unit/drawing" "$unit/N150DesktopRun.cpp" -o run
mkdir messages
printf '#include "ports-kit.h"\n#include <initializer_list>\nconstexpr int B_OK=0;\ninline int64_t system_time() { return porttest::tick; }\n' > messages/OS.h
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize="${SANITIZE:-undefined}" \
    -fno-sanitize-recover=all -no-pie -Imessages -I. -I"$d" -I"$unit/drawing" "$d/qualification.cpp" -o messages/test
messages/test
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -Imessages -I. -I"$d" -I"$unit/drawing" \
    -c "$unit/drawing/N150FrameClient.cpp" -o messages/frame.o
if nm -u run | grep -Eq ' (open|ioctl)(@|$)'; then echo "Unexpected device call" >&2; exit 1; fi
for mode in full window; do
    ./run --cpu "$mode" 480 > cpu
    ./run --server "$mode" 480 > view
    python3 -B "$d/desktop-log.py" "$app/compare-desktop.py"
    python3 -B "$app/compare-desktop.py" cpu view cpu.log view.log --require-receipts > report.json
done
if CORRUPT_DESKTOP=1 ./run --server window 480 > bad 2>&1; then exit 1; fi
grep -q 'pixel mismatch' bad
if ./run --server window 4097 >/dev/null; then exit 1; fi
echo 'PASS staged workload and synthetic logs, host Interface Kit fixture only, GPU=NOT_RUN'
python3 -B "$d/live-run.py" "$work/run"
