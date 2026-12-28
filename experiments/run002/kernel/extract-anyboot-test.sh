#!/bin/bash
# SPDX-License-Identifier: MIT
# Read from a disposable anyboot copy, never an installed disk.
set -euo pipefail
disk=$(realpath "${1:?pass disposable image}")
bfs=$(realpath "${2:?pass host bfs_shell}")
out=$(realpath "${3:?pass existing output directory}")
[[ "$out" =~ ^/[a-zA-Z0-9._/-]+$ ]]
[[ -f "$disk" && -d "$out" && -x "$bfs" ]]
read -r start end < <(python3 - "$disk" <<'PY'
import os
import struct
import sys
with open(sys.argv[1], "rb") as f:
    mbr = f.read(512)
    if len(mbr) != 512 or mbr[510:] != b"\x55\xaa":
        raise SystemExit("not an MBR anyboot copy")
    parts = [mbr[i : i+16] for i in range(446, 510, 16)]
    [(start, count)] = [struct.unpack_from("<II", p, 8) for p in parts if p[4] == 0xeb]
    if start == 0 or count == 0 or (start+count)*512 > os.fstat(f.fileno()).st_size:
        raise SystemExit("invalid BFS partition extent")
    print(start*512, (start+count)*512)
PY
)
shell() { timeout 30 "$bfs" --start-offset "$start" --end-offset "$end" "$disk"; }
lsout=$(printf 'ls /myfs/system/packages\nexit\n' | shell)
mapfile -t hpkg < <(printf '%s\n' "$lsout" | grep -oE 'haiku-[a-zA-Z0-9._~+\-]+\.hpkg$')
test "${#hpkg[@]}" -eq 1
test ! -e "$out/haiku.hpkg"
# Create the host destination first. The pinned fs_shell cp then opens and
# truncates this existing file instead of using HostFSDomain CreateFile/O_CREAT.
: > "$out/haiku.hpkg"
test -f "$out/haiku.hpkg"
precreate_bytes=$(stat -c '%s' "$out/haiku.hpkg")
test "$precreate_bytes" -eq 0
printf 'CP37D_HOST_HPKG_PRECREATE=PASS path=%s size=%s\n' "$out/haiku.hpkg" "$precreate_bytes"
printf 'cd :%s\ncp /myfs/system/packages/%s :haiku.hpkg\nexit\n' "$out" "${hpkg[0]}" | shell
test -s "$out/haiku.hpkg"
hpkg_bytes=$(stat -c '%s' "$out/haiku.hpkg")
printf 'CP37D_HOST_HPKG_EXTRACTION=PASS path=%s size=%s\n' "$out/haiku.hpkg" "$hpkg_bytes"
if [[ ${4:-} == --after-boot ]]; then
	test ! -e "$out/RENKU-N150-RUN002.txt"
	: > "$out/RENKU-N150-RUN002.txt"
	printf 'cd :%s\nls /myfs/home/Desktop\ncp /myfs/home/Desktop/RENKU-N150-RUN002.txt :RENKU-N150-RUN002.txt\nexit\n' "$out" | shell
	test -s "$out/RENKU-N150-RUN002.txt"
report_bytes=$(stat -c '%s' "$out/RENKU-N150-RUN002.txt")
printf 'CP37D_AFTER_BOOT_REPORT_EXTRACTION=PASS path=%s size=%s\n' "$out/RENKU-N150-RUN002.txt" "$report_bytes"
fi
