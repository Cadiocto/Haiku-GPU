#!/bin/bash
# SPDX-License-Identifier: MIT
# Supplement the component link with the pinned module implementation.
# No target execution. Worktrees are not reused for native test fixtures.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(realpath -e "${1:?RenkuOS pin}")
out=$(realpath -e "${2:?evidence directory}")
cd "$here/../../.."
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
run_host() {
	local name=$1
	shift
	local rc=0
	"$@" >"$out/$name.log" 2>&1 || rc=$?
	printf '%s=%d\n' "$name" "$rc" | tee -a "$out/HOST.txt"
	if (( rc )); then tail -n 40 "$out/$name.log"; return "$rc"; fi
	tail -1 "$out/$name.log"
}
run_host TL12_RETURN_EXTRA python3 -B "$here/return-matrix.py" --fixed
run_host MODULE_REFS python3 -B "$here/check-profile-refs.py" . \
	"$os/src/system/kernel/module.cpp" "$os/headers/os/drivers/module.h"
run_host SURFACE_HOST bash "$here/check-host.sh" "$os"
run_host AREA_IPC bash tests/run002-area-ipc/check.sh "$os"
bash "$here/check-desktop-routes.sh"
run_host DESKTOP_PINNED bash tests/run002-m2-desktop/check.sh "$os"
run_host M2_BOOT bash tests/run002-m2-live/check.sh
run_host RCS_DMA bash tests/run002-rcs-dma/check.sh
run_host RCS_WINDOW bash tests/run002-rcs-window/check.sh
run_host FULL_HOST bash experiments/run002/run-host-tests.sh
(cd "$out" && sha256sum TL12_RETURN_EXTRA.log MODULE_REFS.log SURFACE_HOST.log AREA_IPC.log DESKTOP_PINNED.log M2_BOOT.log RCS_DMA.log RCS_WINDOW.log FULL_HOST.log HOST.txt > HOST.sha256)
